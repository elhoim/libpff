/*
 * Functions to create a synthetic PFF file image for testing
 *
 * Copyright (C) 2008-2026, Joachim Metz <joachim.metz@gmail.com>
 *
 * Refer to AUTHORS for acknowledgements.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#if !defined( _PFF_TEST_IMAGE_H )
#define _PFF_TEST_IMAGE_H

#include <common.h>
#include <system_string.h>
#include <types.h>

#if defined( __cplusplus )
extern "C" {
#endif

/* The file format types
 */
#define PFF_TEST_IMAGE_TYPE_32BIT			32
#define PFF_TEST_IMAGE_TYPE_64BIT			64
#define PFF_TEST_IMAGE_TYPE_64BIT_4K_PAGE		4096

#define PFF_TEST_IMAGE_FLAG_COMPRESSIBLE_ENCRYPTION	0x01
#define PFF_TEST_IMAGE_FLAG_DELETED_ITEMS		0x02
/* Only supported by the 64-bit 4k page type
 */
#define PFF_TEST_IMAGE_FLAG_COMPRESSED_BLOCKS		0x04
/* The record entries of the recipients tables are stored in a tree with 2 levels
 */
#define PFF_TEST_IMAGE_FLAG_RECORD_ENTRIES_TREE		0x08

#define PFF_TEST_IMAGE_MAXIMUM_SIZE			( 1024 * 512 )
#define PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_ENTRIES	1024

/* The identifiers of the items in the image
 */
#define PFF_TEST_IMAGE_IDENTIFIER_ROOT_FOLDER		0x00000122UL
#define PFF_TEST_IMAGE_IDENTIFIER_SEARCH_FOLDER		0x00002223UL
#define PFF_TEST_IMAGE_IDENTIFIER_SUBTREE_FOLDER	0x00008022UL
#define PFF_TEST_IMAGE_IDENTIFIER_INBOX_FOLDER		0x00008042UL
#define PFF_TEST_IMAGE_IDENTIFIER_DELETED_FOLDER	0x00008062UL
#define PFF_TEST_IMAGE_IDENTIFIER_ASSOCIATED_CONTENT	0x00008028UL
#define PFF_TEST_IMAGE_IDENTIFIER_FIRST_MESSAGE		0x00200024UL
#define PFF_TEST_IMAGE_IDENTIFIER_ORPHAN_MESSAGE	0x00200f04UL
#define PFF_TEST_IMAGE_IDENTIFIER_DELETED_MESSAGE	0x00201004UL

/* The messages in the inbox folder
 * 0 has attachments and recipients, 1 uses ASCII strings, the others have a specific message class
 */
#define PFF_TEST_IMAGE_NUMBER_OF_MESSAGES		17

#define PFF_TEST_IMAGE_NUMBER_OF_ATTACHMENTS		5
#define PFF_TEST_IMAGE_NUMBER_OF_RECIPIENTS		5

typedef struct pff_test_image_index_entry pff_test_image_index_entry_t;

struct pff_test_image_index_entry
{
	/* The identifier
	 */
	uint32_t identifier;

	/* The data identifier or the file offset
	 */
	uint32_t value;

	/* The local descriptors identifier or the data size
	 */
	uint32_t sub_value;

	/* The parent identifier
	 */
	uint32_t parent_identifier;
};

typedef struct pff_test_image pff_test_image_t;

struct pff_test_image
{
	/* The data
	 */
	uint8_t data[ PFF_TEST_IMAGE_MAXIMUM_SIZE ];

	/* The data size
	 */
	size_t data_size;

	/* The file format type
	 */
	int type;

	/* The flags
	 */
	uint8_t flags;

	/* The current offset
	 */
	size_t offset;

	/* The next block identifier
	 */
	uint32_t next_identifier;

	/* The (file) offsets index entries
	 */
	pff_test_image_index_entry_t offsets_index[ PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_ENTRIES ];

	/* The number of (file) offsets index entries
	 */
	int number_of_offsets_index_entries;

	/* The descriptors index entries
	 */
	pff_test_image_index_entry_t descriptors_index[ PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_ENTRIES ];

	/* The number of descriptors index entries
	 */
	int number_of_descriptors_index_entries;

	/* The offset of the root node of the descriptors index
	 */
	size_t descriptors_index_offset;

	/* The offset of the root node of the (file) offsets index
	 */
	size_t offsets_index_offset;

	/* The offset of the unallocated data blocks
	 */
	size_t unallocated_data_offset;
};

int pff_test_image_initialize(
     pff_test_image_t **image,
     int type,
     uint8_t flags );

void pff_test_image_free(
      pff_test_image_t **image );

const pff_test_image_index_entry_t *pff_test_image_get_descriptor(
                                     pff_test_image_t *image,
                                     uint32_t identifier );

const pff_test_image_index_entry_t *pff_test_image_get_block(
                                     pff_test_image_t *image,
                                     uint32_t identifier );

int pff_test_image_write_file(
     pff_test_image_t *image,
     const system_character_t *filename );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _PFF_TEST_IMAGE_H ) */
