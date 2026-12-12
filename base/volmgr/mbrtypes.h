/**********************************************************************
 * FILE: mbrtypes.h
 * PURPOSE: C definitions of MBR partition types that can be used by clients/drivers
 * PROJECT: DragonWare Base System
 * DATE: 12-2026
 * AUTHOR: Aggelos Tselios <aggelostselios777@gmail.com>
 * LICENSE: CC0-1.0 (https://spdx.org/licenses/CC0-1.0.html)
 ***********************************************************************/

#pragma once

/***********************************************************************************
 * This header is left to the public domain. I found nothing better ready to drop in,
 * so instead of wasting your time retyping all this by hand and checking the Wikipedia
 * article, you can just use this file if you want to have defines about different MBR
 * partition types.
 *
 * NOTE: Incomplete, some types are deliberately not implemented. Eg. Different hidden FAT16
 * types that aren't standardized.
 ***********************************************************************************/

/**
 * @brief A collection of different MBR partition types.
 * Taken from https://en.wikipedia.org/wiki/Partition_type#List_of_partition_IDs
 */
typedef enum _MBRPartitionType : unsigned char {
        MBR_PARTITION_EMPTY,
        MBR_PARTITION_FAT12,
        MBR_PARTITION_XENIX_ROOT,
        MBR_PARTITION_XENIX_USR,
        MBR_PARTITION_FAT16_LESS_32M,
        MBR_PARTITION_EXTENDED_CHS,
        MBR_PARTITION_FAT16B,
        MBR_PARTITION_NTFS,
        MBR_PARTITION_HPFS  = 7,
        MBR_PARTITION_EXFAT = 7,
        MBR_PARTITION_QNX   = 7,
        MBR_PARTITION_AIX_BOOT,
        MBR_PARTITION_OS2_BOOTMGR = 0xA,
        MBR_PARTITION_FAT32_CHS,
        MBR_PARTITION_FAT32_LBA,
        MBR_PARTITION_FAT16B_LBA   = 0xE,
        MBR_PARTITION_EXTENDED_LBA = 0xF,
        MBR_PARTITION_JFS          = 0x35,
        MBR_PARTITION_LINUX_OLD    = 0x41,
        MBR_PARTITION_LINUX_SWAP_OLD,
        MBR_PARTITION_LINUX_NATIVE_OLD,
        MBR_PARTITION_UFS_GNUHURD_OLD = 0x63,
        MBR_PARTITION_NETWARE_FS,
        MBR_PARTITION_NETWARE_FS386,
        MBR_PARTITION_MINIX_OLD = 0x80,
        MBR_PARTITION_MINIX,
        MBR_PARTITION_LINUX_SWAP,
        MBR_PARTITION_GNUHURD_SWAP = 0x82,
        MBR_PARTITION_GNUHURD_FILESYSTEM,
        MBR_PARTITION_LINUX_PRIMARY      = 0x83,
        MBR_PARTITION_LINUX_EXTENDED     = 0x85,
        MBR_PARTITION_AMOEBA             = 0x93,
        MBR_PARTITION_ISO9660            = 0x96,
        MBR_PARTITION_APPLE_UFS          = 0xA8,
        MBR_PARTITION_HFS                = 0xAF,
        MBR_PARTITION_GPT_PROTECTIVE_MBR = 0xEE,
        MBR_PARTITION_EFI_SYSTEM,
        MBR_PARTITION_XENIX_BADBLOCK_TABLE = 0xFF
} MBRPartitionType;
