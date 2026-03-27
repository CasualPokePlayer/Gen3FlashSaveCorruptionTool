#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <gba.h>

#ifdef INCLUDE_EMERALD_SAVE
#include "emerald_save.h"
#define GEN3_SAVE_DATA emerald_save
#elif INCLUDE_SAPPHIRE_SAVE
#include "sapphire_save.h"
#define GEN3_SAVE_DATA sapphire_save
#elif INCLUDE_FIRERED_SAVE
#include "firered_save.h"
#define GEN3_SAVE_DATA firered_save
#endif


#define NO_UNROLL _Pragma("GCC unroll 0")
#define FORCE_INLINE inline __attribute__((always_inline))
#define NO_INLINE __attribute__((noinline))

#define FLASH_BASE ((vu8 *)0xE000000)

#define FLASH_READ(addr) (*(vu8 *)(FLASH_BASE + (addr)))
#define FLASH_WRITE(addr, data) ((*(vu8 *)(FLASH_BASE + (addr))) = (data))

#define FLASH_DELAY() do { for (vu16 i = 20000; i != 0; i--) {} } while (0)

#define FLASH_SECTOR_COUNT 32
#define FLASH_SECTORS_PER_BANK 16
#define FLASH_BYTES_PER_SECTOR 4096
#define FLASH_SECTOR_SHIFT 12

IWRAM_CODE static u16 ReadFlashID()
{
	FLASH_WRITE(0x5555, 0xAA);
	FLASH_WRITE(0x2AAA, 0x55);
	FLASH_WRITE(0x5555, 0x90);
	FLASH_DELAY();

	u16 flashId;
	flashId = FLASH_READ(1) << 8;
	flashId |= FLASH_READ(0);

	FLASH_WRITE(0x5555, 0xAA);
	FLASH_WRITE(0x2AAA, 0x55);
	FLASH_WRITE(0x5555, 0xF0);
	FLASH_WRITE(0x5555, 0xF0);
	FLASH_DELAY();

	return flashId;
}

IWRAM_CODE static void SwitchFlashBank(u8 bankNum)
{
	FLASH_WRITE(0x5555, 0xAA);
	FLASH_WRITE(0x2AAA, 0x55);
	FLASH_WRITE(0x5555, 0xB0);
	FLASH_WRITE(0x0000, bankNum);
}

IWRAM_CODE static bool EraseSector(u16 sectorNum)
{
	vu8* addr = FLASH_BASE + (sectorNum << FLASH_SECTOR_SHIFT);

	FLASH_WRITE(0x5555, 0xAA);
	FLASH_WRITE(0x2AAA, 0x55);
	FLASH_WRITE(0x5555, 0x80);
	FLASH_WRITE(0x5555, 0xAA);
	FLASH_WRITE(0x2AAA, 0x55);

	*addr = 0x30;

	while (true)
	{
		u8 status = *addr;
		if (status == 0xFF)
		{
			return true;
		}

		if (status & 0x20)
		{
			FLASH_WRITE(0x5555, 0xF0);
			return false;
		}
	}
}

IWRAM_CODE static bool ProgramByte(u16 sectorNum, u16 byteOffset, u8 val)
{
	vu8* addr = FLASH_BASE + (sectorNum << FLASH_SECTOR_SHIFT) + byteOffset;

	FLASH_WRITE(0x5555, 0xAA);
	FLASH_WRITE(0x2AAA, 0x55);
	FLASH_WRITE(0x5555, 0xA0);

	*addr = val;

	while (true)
	{
		u8 status = *addr;
		if (status == val)
		{
			return true;
		}

		if (status & 0x20)
		{
			FLASH_WRITE(0x5555, 0xF0);
			return false;
		}
	}
}

IWRAM_CODE static u16 ReadFlashU16(vu8* addr)
{
	u8 data[sizeof(u16)];
	for (u8 i = 0; i < sizeof(u16); i++)
	{
		data[i] = addr[i];
	}

	u16 ret;
	memcpy(&ret, data, sizeof(u16));
	return ret;
}

IWRAM_CODE static u32 ReadFlashU32(vu8* addr)
{
	u8 data[sizeof(u32)];
	for (u8 i = 0; i < sizeof(u32); i++)
	{
		data[i] = addr[i];
	}

	u32 ret;
	memcpy(&ret, data, sizeof(u32));
	return ret;
}

IWRAM_CODE static u16 CalculateSectorChecksum(u8 sectorNum)
{
	vu8* sectorAddr = FLASH_BASE + (sectorNum << FLASH_SECTOR_SHIFT);

	u32 checksum = 0;
	NO_UNROLL for (u16 i = 0; i < (FLASH_BYTES_PER_SECTOR - 128); i += sizeof(u32))
	{
		u32 data = ReadFlashU32(&sectorAddr[i]);
		checksum += data;
	}

	return (checksum >> 16) + checksum;
}

IWRAM_CODE static u16 GetStoredSectorChecksum(u8 sectorNum)
{
	vu8* sectorAddr = FLASH_BASE + (sectorNum << FLASH_SECTOR_SHIFT);
	return ReadFlashU16(&sectorAddr[FLASH_BYTES_PER_SECTOR - 10]);
}

IWRAM_CODE static u16 GetStoredSectorId(u8 sectorNum)
{
	vu8* sectorAddr = FLASH_BASE + (sectorNum << FLASH_SECTOR_SHIFT);
	return ReadFlashU16(&sectorAddr[FLASH_BYTES_PER_SECTOR - 12]);
}

IWRAM_CODE static u16 GetSaveInterruptPoint(u8 sectorNum)
{
	vu8* sectorAddr = FLASH_BASE + (sectorNum << FLASH_SECTOR_SHIFT);

	u16 numFFs = 0;
	NO_UNROLL for (u16 i = FLASH_BYTES_PER_SECTOR - 1; i >= 0; i--)
	{
		if (sectorAddr[i] != 0xFF)
		{
			break;
		}

		numFFs++;

		if (i == 0)
		{
			break;
		}
	}

	return FLASH_BYTES_PER_SECTOR - numFFs;
}

IWRAM_CODE static void ReportSaveSectorInfo(void)
{
	printf("Sect|CChk|SChk|ID   |IntPnt\n");

	// only check the first 14 sectors (save slot 1)
	NO_UNROLL for (u8 i = 0; i < 14; i++)
	{
		u8 sectorNum = i;
		if (sectorNum >= FLASH_SECTORS_PER_BANK)
		{
			sectorNum -= FLASH_SECTORS_PER_BANK;
		}

		if (sectorNum == 0)
		{
			SwitchFlashBank(i >= FLASH_SECTORS_PER_BANK ? 1 : 0);
		}

		u16 checksum = CalculateSectorChecksum(sectorNum);
		u16 storedChecksum = GetStoredSectorChecksum(sectorNum);
		u16 storedSectorId = GetStoredSectorId(sectorNum);
		u16 saveInterruptPoint = GetSaveInterruptPoint(sectorNum);

		printf("%4d|%04X|%04X|%5d|%d\n", i, checksum, storedChecksum, storedSectorId, saveInterruptPoint);
	}
}

IWRAM_CODE static void WriteGen3Save(void)
{
	printf(CON_CLS());
#ifdef INCLUDE_EMERALD_SAVE
	printf("Writing Emerald save");
#elif INCLUDE_SAPPHIRE_SAVE
	printf("Writing R/S save");
#elif INCLUDE_FIRERED_SAVE
	printf("Writing FireRed save");
#endif

	NO_UNROLL for (u8 i = 0; i < FLASH_SECTOR_COUNT; i++)
	{
		u8 sectorNum = i;
		if (sectorNum >= FLASH_SECTORS_PER_BANK)
		{
			sectorNum -= FLASH_SECTORS_PER_BANK;
		}

		if (sectorNum == 0)
		{
			SwitchFlashBank(i >= FLASH_SECTORS_PER_BANK ? 1 : 0);
		}

		while (!EraseSector(sectorNum))
		{
			// wait until the sector is successfully erased
		}

		NO_UNROLL for (u16 j = 0; j < FLASH_BYTES_PER_SECTOR; j++)
		{
			u8 b = GEN3_SAVE_DATA[(i << FLASH_SECTOR_SHIFT) + j];
			while (!ProgramByte(sectorNum, j, b))
			{
				// wait until the byte is written
			}
		}
	}
}

#define REG_WAITCNT (*(vu16 *)(REG_BASE + 0x204))
#define WAITCNT_SRAM_8 (3 << 0)
#define WAITCNT_SRAM_MASK (3 << 0)

IWRAM_DATA static u16 FlashId;

IWRAM_CODE static void ReportFlashType(void)
{
	if (FlashId == 0)
	{
		FlashId = ReadFlashID();
	}

	if (FlashId == 0x09C2)
	{
		printf("Flash Chip: Macronix MX29L010\n");
	}
	else if (FlashId == 0x1362)
	{
		printf("Flash Chip: Sanyo LE26FV10N1TS");
	}
	else
	{
		printf("Unknown Flash Chip: %04X\n", FlashId);
	}
}

// for emu autodetection purposes (if gamecode wasn't enough)
#pragma GCC push_options
#pragma GCC optimize("O0")
static __attribute__((aligned(4))) const char* FLASH_LIB_STR = "FLASH1M_V103";
#pragma GCC pop_options

IWRAM_CODE int main()
{
	irqInit();
	irqEnable(IRQ_VBLANK);

	consoleDemoInit();

	REG_WAITCNT = (REG_WAITCNT & ~WAITCNT_SRAM_MASK) | WAITCNT_SRAM_8;
	bool waiting_for_abss_release = false;

	while (true)
	{
		VBlankIntrWait();

		printf(CON_CLS());
		ReportFlashType();
		ReportSaveSectorInfo();

#ifdef INCLUDE_EMERALD_SAVE
		printf("\n\n\nABSS -> Write Emerald Save");
#elif INCLUDE_SAPPHIRE_SAVE
		printf("\n\n\nABSS -> Write R/S Save");
#elif INCLUDE_FIRERED_SAVE
		printf("\n\n\nABSS -> Write FireRed Save");
#endif

		while (true)
		{
			VBlankIntrWait();

			if ((~REG_KEYINPUT & (KEY_START | KEY_SELECT | KEY_B | KEY_A)) == (KEY_START | KEY_SELECT | KEY_B | KEY_A))
			{
				if (!waiting_for_abss_release)
				{
					WriteGen3Save();
					waiting_for_abss_release = true;
					break;
				}
			}
			else
			{
				waiting_for_abss_release = false;
			}
		}
	}
}
