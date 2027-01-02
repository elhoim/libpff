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

/* The image is created according to:
 * documentation/Personal Folder File (PFF) format.asciidoc
 */

#include <common.h>
#include <byte_stream.h>
#include <file_stream.h>
#include <memory.h>
#include <narrow_string.h>
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "pff_test_image.h"

#define PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_HEAP_VALUES	128
#define PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_SUB_NODES	32
#define PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_PROPERTIES	64

/* The value types
 */
#define PFF_TEST_IMAGE_INT16				0x0002
#define PFF_TEST_IMAGE_INT32				0x0003
#define PFF_TEST_IMAGE_FLOAT				0x0004
#define PFF_TEST_IMAGE_DOUBLE				0x0005
#define PFF_TEST_IMAGE_CURRENCY				0x0006
#define PFF_TEST_IMAGE_APPTIME				0x0007
#define PFF_TEST_IMAGE_ERROR				0x000a
#define PFF_TEST_IMAGE_BOOLEAN				0x000b
#define PFF_TEST_IMAGE_OBJECT				0x000d
#define PFF_TEST_IMAGE_INT64				0x0014
#define PFF_TEST_IMAGE_ASCII				0x001e
#define PFF_TEST_IMAGE_UNICODE				0x001f
#define PFF_TEST_IMAGE_FILETIME				0x0040
#define PFF_TEST_IMAGE_GUID				0x0048
#define PFF_TEST_IMAGE_BINARY				0x0102
#define PFF_TEST_IMAGE_MULTI_VALUE			0x1000

typedef struct pff_test_image_property pff_test_image_property_t;

struct pff_test_image_property
{
	/* The entry type
	 */
	uint16_t entry_type;

	/* The value type
	 */
	uint16_t value_type;

	/* The value of fixed size values
	 */
	uint32_t value;

	/* The data, a string for ASCII and Unicode values
	 */
	const void *data;

	/* The data size
	 */
	size_t data_size;
};

typedef struct pff_test_image_heap pff_test_image_heap_t;

struct pff_test_image_heap
{
	uint8_t data[ 8192 ];
	size_t data_size;
	uint16_t offsets[ PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_HEAP_VALUES + 1 ];
	int number_of_values;
	pff_test_image_index_entry_t sub_nodes[ PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_SUB_NODES ];
	int number_of_sub_nodes;
};

/* The 64-bit value used for all FILETIME values
 */
static const uint8_t pff_test_image_filetime[ 8 ] = {
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xd0, 0x01 };

/* Writes a little-endian value
 */
void pff_test_image_set_value(
      uint8_t *data,
      uint64_t value,
      size_t size )
{
	size_t index = 0;

	for( index = 0;
	     index < size;
	     index++ )
	{
		data[ index ] = (uint8_t) ( value & 0xff );
		value       >>= 8;
	}
}

/* Calculates the weak CRC-32, which is a CRC-32 without initial and final XOR
 */
uint32_t pff_test_image_checksum(
          const uint8_t *data,
          size_t data_size )
{
	size_t data_index = 0;
	uint32_t checksum = 0;
	int bit_index     = 0;

	for( data_index = 0;
	     data_index < data_size;
	     data_index++ )
	{
		checksum ^= data[ data_index ];

		for( bit_index = 0;
		     bit_index < 8;
		     bit_index++ )
		{
			if( ( checksum & 1 ) != 0 )
			{
				checksum = ( checksum >> 1 ) ^ 0xedb88320UL;
			}
			else
			{
				checksum >>= 1;
			}
		}
	}
	return( checksum );
}

/* Encrypts data with compressible encryption
 * The table is the inverse of the decryption table in libpff_encryption.c
 */
void pff_test_image_encrypt(
      uint8_t *data,
      size_t data_size )
{
	static const uint8_t decryption_table[ 256 ] = {
		0x47, 0xf1, 0xb4, 0xe6, 0x0b, 0x6a, 0x72, 0x48, 0x85, 0x4e, 0x9e, 0xeb, 0xe2, 0xf8, 0x94, 0x53,
		0xe0, 0xbb, 0xa0, 0x02, 0xe8, 0x5a, 0x09, 0xab, 0xdb, 0xe3, 0xba, 0xc6, 0x7c, 0xc3, 0x10, 0xdd,
		0x39, 0x05, 0x96, 0x30, 0xf5, 0x37, 0x60, 0x82, 0x8c, 0xc9, 0x13, 0x4a, 0x6b, 0x1d, 0xf3, 0xfb,
		0x8f, 0x26, 0x97, 0xca, 0x91, 0x17, 0x01, 0xc4, 0x32, 0x2d, 0x6e, 0x31, 0x95, 0xff, 0xd9, 0x23,
		0xd1, 0x00, 0x5e, 0x79, 0xdc, 0x44, 0x3b, 0x1a, 0x28, 0xc5, 0x61, 0x57, 0x20, 0x90, 0x3d, 0x83,
		0xb9, 0x43, 0xbe, 0x67, 0xd2, 0x46, 0x42, 0x76, 0xc0, 0x6d, 0x5b, 0x7e, 0xb2, 0x0f, 0x16, 0x29,
		0x3c, 0xa9, 0x03, 0x54, 0x0d, 0xda, 0x5d, 0xdf, 0xf6, 0xb7, 0xc7, 0x62, 0xcd, 0x8d, 0x06, 0xd3,
		0x69, 0x5c, 0x86, 0xd6, 0x14, 0xf7, 0xa5, 0x66, 0x75, 0xac, 0xb1, 0xe9, 0x45, 0x21, 0x70, 0x0c,
		0x87, 0x9f, 0x74, 0xa4, 0x22, 0x4c, 0x6f, 0xbf, 0x1f, 0x56, 0xaa, 0x2e, 0xb3, 0x78, 0x33, 0x50,
		0xb0, 0xa3, 0x92, 0xbc, 0xcf, 0x19, 0x1c, 0xa7, 0x63, 0xcb, 0x1e, 0x4d, 0x3e, 0x4b, 0x1b, 0x9b,
		0x4f, 0xe7, 0xf0, 0xee, 0xad, 0x3a, 0xb5, 0x59, 0x04, 0xea, 0x40, 0x55, 0x25, 0x51, 0xe5, 0x7a,
		0x89, 0x38, 0x68, 0x52, 0x7b, 0xfc, 0x27, 0xae, 0xd7, 0xbd, 0xfa, 0x07, 0xf4, 0xcc, 0x8e, 0x5f,
		0xef, 0x35, 0x9c, 0x84, 0x2b, 0x15, 0xd5, 0x77, 0x34, 0x49, 0xb6, 0x12, 0x0a, 0x7f, 0x71, 0x88,
		0xfd, 0x9d, 0x18, 0x41, 0x7d, 0x93, 0xd8, 0x58, 0x2c, 0xce, 0xfe, 0x24, 0xaf, 0xde, 0xb8, 0x36,
		0xc8, 0xa1, 0x80, 0xa6, 0x99, 0x98, 0xa8, 0x2f, 0x0e, 0x81, 0x65, 0x73, 0xe4, 0xc2, 0xa2, 0x8a,
		0xd4, 0xe1, 0x11, 0xd0, 0x08, 0x8b, 0x2a, 0xf2, 0xed, 0x9a, 0x64, 0x3f, 0xc1, 0x6c, 0xf9, 0xec };

	uint8_t encryption_table[ 256 ];

	size_t data_index = 0;
	int table_index   = 0;

	for( table_index = 0;
	     table_index < 256;
	     table_index++ )
	{
		encryption_table[ decryption_table[ table_index ] ] = (uint8_t) table_index;
	}
	for( data_index = 0;
	     data_index < data_size;
	     data_index++ )
	{
		data[ data_index ] = encryption_table[ data[ data_index ] ];
	}
}

/* The size of the block and index identifiers and (file) offsets
 */
size_t pff_test_image_get_word_size(
        pff_test_image_t *image )
{
	if( image->type == PFF_TEST_IMAGE_TYPE_32BIT )
	{
		return( 4 );
	}
	return( 8 );
}

size_t pff_test_image_get_page_size(
        pff_test_image_t *image )
{
	if( image->type == PFF_TEST_IMAGE_TYPE_64BIT_4K_PAGE )
	{
		return( 4096 );
	}
	return( 512 );
}

void pff_test_image_align_offset(
      pff_test_image_t *image,
      size_t alignment )
{
	image->offset = ( ( image->offset + alignment - 1 ) / alignment ) * alignment;
}

/* Stores data as a zlib stream with a single uncompressed deflate block
 * Returns the size of the compressed data
 */
size_t pff_test_image_compress(
        uint8_t *compressed_data,
        const uint8_t *data,
        size_t data_size )
{
	size_t data_index    = 0;
	uint32_t lower_value = 1;
	uint32_t upper_value = 0;

	compressed_data[ 0 ] = 0x78;
	compressed_data[ 1 ] = 0x01;
	compressed_data[ 2 ] = 0x01;

	pff_test_image_set_value(
	 &( compressed_data[ 3 ] ),
	 data_size,
	 2 );
	pff_test_image_set_value(
	 &( compressed_data[ 5 ] ),
	 ~data_size,
	 2 );

	for( data_index = 0;
	     data_index < data_size;
	     data_index++ )
	{
		compressed_data[ 7 + data_index ] = data[ data_index ];

		lower_value = ( lower_value + data[ data_index ] ) % 65521;
		upper_value = ( upper_value + lower_value ) % 65521;
	}
	/* The Adler-32 checksum is stored in big-endian
	 */
	compressed_data[ 7 + data_size ]  = (uint8_t) ( upper_value >> 8 );
	compressed_data[ 8 + data_size ]  = (uint8_t) ( upper_value & 0xff );
	compressed_data[ 9 + data_size ]  = (uint8_t) ( lower_value >> 8 );
	compressed_data[ 10 + data_size ] = (uint8_t) ( lower_value & 0xff );

	return( data_size + 11 );
}

/* Writes a (data) block and adds it to the (file) offsets index
 * Returns the block identifier
 */
uint32_t pff_test_image_write_block(
          pff_test_image_t *image,
          const uint8_t *data,
          size_t data_size,
          int is_internal )
{
	uint8_t *block_data      = NULL;
	uint8_t *footer_data     = NULL;
	size_t alignment         = 64;
	size_t block_size        = 0;
	size_t footer_size       = 16;
	size_t stored_size       = 0;
	uint32_t checksum        = 0;
	uint32_t identifier      = 0;
	int entry_index          = 0;

	if( image->type == PFF_TEST_IMAGE_TYPE_32BIT )
	{
		footer_size = 12;
	}
	else if( image->type == PFF_TEST_IMAGE_TYPE_64BIT_4K_PAGE )
	{
		alignment   = 512;
		footer_size = 24;
	}
	identifier = image->next_identifier;

	if( is_internal != 0 )
	{
		identifier |= 2;
	}
	image->next_identifier += 4;

	pff_test_image_align_offset(
	 image,
	 alignment );

	stored_size = data_size;

	if( ( image->flags & PFF_TEST_IMAGE_FLAG_COMPRESSED_BLOCKS ) != 0 )
	{
		stored_size += 11;
	}
	block_size = ( ( stored_size + footer_size + alignment - 1 ) / alignment ) * alignment;

	if( ( ( image->offset + block_size ) > PFF_TEST_IMAGE_MAXIMUM_SIZE )
	 || ( image->number_of_offsets_index_entries >= PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_ENTRIES ) )
	{
		return( 0 );
	}
	block_data = &( image->data[ image->offset ] );

	if( ( image->flags & PFF_TEST_IMAGE_FLAG_COMPRESSED_BLOCKS ) != 0 )
	{
		pff_test_image_compress(
		 block_data,
		 data,
		 data_size );
	}
	else
	{
		memory_copy(
		 block_data,
		 data,
		 data_size );
	}
	if( ( is_internal == 0 )
	 && ( ( image->flags & PFF_TEST_IMAGE_FLAG_COMPRESSIBLE_ENCRYPTION ) != 0 ) )
	{
		pff_test_image_encrypt(
		 block_data,
		 stored_size );
	}
	checksum    = pff_test_image_checksum(
	               block_data,
	               stored_size );
	footer_data = &( block_data[ block_size - footer_size ] );

	pff_test_image_set_value(
	 footer_data,
	 stored_size,
	 2 );

	if( image->type == PFF_TEST_IMAGE_TYPE_32BIT )
	{
		pff_test_image_set_value(
		 &( footer_data[ 4 ] ),
		 identifier,
		 4 );
		pff_test_image_set_value(
		 &( footer_data[ 8 ] ),
		 checksum,
		 4 );
	}
	else
	{
		pff_test_image_set_value(
		 &( footer_data[ 4 ] ),
		 checksum,
		 4 );
		pff_test_image_set_value(
		 &( footer_data[ 8 ] ),
		 identifier,
		 8 );
	}
	if( image->type == PFF_TEST_IMAGE_TYPE_64BIT_4K_PAGE )
	{
		pff_test_image_set_value(
		 &( footer_data[ 16 ] ),
		 2,
		 2 );
		pff_test_image_set_value(
		 &( footer_data[ 18 ] ),
		 data_size,
		 2 );
	}
	entry_index = image->number_of_offsets_index_entries++;

	image->offsets_index[ entry_index ].identifier = identifier;
	image->offsets_index[ entry_index ].value      = (uint32_t) image->offset;
	image->offsets_index[ entry_index ].sub_value  = (uint32_t) stored_size;

	image->offset += block_size;

	return( identifier );
}

/* Writes the local descriptors of the sub nodes
 * Returns the block identifier or 0 if there are no sub nodes
 */
uint32_t pff_test_image_write_local_descriptors(
          pff_test_image_t *image,
          const pff_test_image_index_entry_t *sub_nodes,
          int number_of_sub_nodes )
{
	uint8_t data[ 8 + ( PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_SUB_NODES * 24 ) ];

	pff_test_image_index_entry_t sorted_sub_nodes[ PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_SUB_NODES ];
	pff_test_image_index_entry_t entry;

	size_t data_offset = 0;
	size_t word_size   = 0;
	int entry_index    = 0;
	int sort_index     = 0;

	if( number_of_sub_nodes == 0 )
	{
		return( 0 );
	}
	for( entry_index = 0;
	     entry_index < number_of_sub_nodes;
	     entry_index++ )
	{
		entry = sub_nodes[ entry_index ];

		for( sort_index = entry_index;
		     ( sort_index > 0 ) && ( sorted_sub_nodes[ sort_index - 1 ].identifier > entry.identifier );
		     sort_index-- )
		{
			sorted_sub_nodes[ sort_index ] = sorted_sub_nodes[ sort_index - 1 ];
		}
		sorted_sub_nodes[ sort_index ] = entry;
	}
	word_size = pff_test_image_get_word_size(
	             image );

	memory_set(
	 data,
	 0,
	 sizeof( data ) );

	data[ 0 ] = 0x02;

	pff_test_image_set_value(
	 &( data[ 2 ] ),
	 number_of_sub_nodes,
	 2 );

	data_offset = ( word_size == 4 ) ? 4 : 8;

	for( entry_index = 0;
	     entry_index < number_of_sub_nodes;
	     entry_index++ )
	{
		pff_test_image_set_value(
		 &( data[ data_offset ] ),
		 sorted_sub_nodes[ entry_index ].identifier,
		 word_size );
		pff_test_image_set_value(
		 &( data[ data_offset + word_size ] ),
		 sorted_sub_nodes[ entry_index ].value,
		 word_size );
		pff_test_image_set_value(
		 &( data[ data_offset + ( 2 * word_size ) ] ),
		 sorted_sub_nodes[ entry_index ].sub_value,
		 word_size );

		data_offset += 3 * word_size;
	}
	return( pff_test_image_write_block(
	         image,
	         data,
	         data_offset,
	         1 ) );
}

void pff_test_image_heap_initialize(
      pff_test_image_heap_t *heap,
      uint8_t table_type )
{
	memory_set(
	 heap,
	 0,
	 sizeof( pff_test_image_heap_t ) );

	heap->data[ 2 ] = 0xec;
	heap->data[ 3 ] = table_type;
	heap->data_size = 12;
}

/* Adds a value to the heap
 * Returns the (HID) reference of the value
 */
uint32_t pff_test_image_heap_add(
          pff_test_image_heap_t *heap,
          const uint8_t *data,
          size_t data_size )
{
	if( ( heap->number_of_values >= PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_HEAP_VALUES )
	 || ( data_size > ( 7168 - heap->data_size ) ) )
	{
		return( 0 );
	}
	heap->offsets[ heap->number_of_values++ ] = (uint16_t) heap->data_size;

	if( data_size > 0 )
	{
		memory_copy(
		 &( heap->data[ heap->data_size ] ),
		 data,
		 data_size );
	}
	heap->data_size += data_size;

	return( (uint32_t) heap->number_of_values << 5 );
}

void pff_test_image_heap_add_sub_node(
      pff_test_image_heap_t *heap,
      uint32_t identifier,
      uint32_t data_identifier,
      uint32_t local_descriptors_identifier )
{
	if( heap->number_of_sub_nodes < PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_SUB_NODES )
	{
		heap->sub_nodes[ heap->number_of_sub_nodes ].identifier = identifier;
		heap->sub_nodes[ heap->number_of_sub_nodes ].value      = data_identifier;
		heap->sub_nodes[ heap->number_of_sub_nodes ].sub_value  = local_descriptors_identifier;

		heap->number_of_sub_nodes++;
	}
}

/* Adds a value that is stored outside of the heap, as 2 blocks in an array if it is large
 * Returns the local descriptor identifier of the value
 */
uint32_t pff_test_image_heap_add_external(
          pff_test_image_t *image,
          pff_test_image_heap_t *heap,
          const uint8_t *data,
          size_t data_size )
{
	uint8_t array_data[ 24 ];

	size_t first_size   = 0;
	size_t word_size    = 0;
	uint32_t identifier = 0;
	uint32_t local      = 0;

	local = ( (uint32_t) ( 0x101 + heap->number_of_sub_nodes ) << 5 ) | 0x1f;

	if( data_size <= 1024 )
	{
		identifier = pff_test_image_write_block(
		              image,
		              data,
		              data_size,
		              0 );
	}
	else
	{
		word_size  = pff_test_image_get_word_size(
		              image );
		first_size = data_size / 2;

		array_data[ 0 ] = 0x01;
		array_data[ 1 ] = 0x01;

		pff_test_image_set_value(
		 &( array_data[ 2 ] ),
		 2,
		 2 );
		pff_test_image_set_value(
		 &( array_data[ 4 ] ),
		 data_size,
		 4 );

		identifier = pff_test_image_write_block(
		              image,
		              data,
		              first_size,
		              0 );

		pff_test_image_set_value(
		 &( array_data[ 8 ] ),
		 identifier,
		 word_size );

		identifier = pff_test_image_write_block(
		              image,
		              &( data[ first_size ] ),
		              data_size - first_size,
		              0 );

		pff_test_image_set_value(
		 &( array_data[ 8 + word_size ] ),
		 identifier,
		 word_size );

		identifier = pff_test_image_write_block(
		              image,
		              array_data,
		              8 + ( 2 * word_size ),
		              1 );
	}
	pff_test_image_heap_add_sub_node(
	 heap,
	 local,
	 identifier,
	 0 );

	return( local );
}

/* Determines the data of a value
 * Returns the size of the data
 */
size_t pff_test_image_get_value_data(
        const pff_test_image_property_t *property,
        uint8_t *value_data,
        size_t value_data_size )
{
	const char *string   = NULL;
	size_t data_size     = 0;
	size_t string_index  = 0;
	size_t string_length = 0;

	if( ( property->value_type == PFF_TEST_IMAGE_ASCII )
	 || ( property->value_type == PFF_TEST_IMAGE_UNICODE ) )
	{
		string        = (const char *) property->data;
		string_length = narrow_string_length(
		                 string );

		for( string_index = 0;
		     ( string_index < string_length ) && ( data_size < ( value_data_size - 1 ) );
		     string_index++ )
		{
			value_data[ data_size++ ] = (uint8_t) string[ string_index ];

			if( property->value_type == PFF_TEST_IMAGE_UNICODE )
			{
				value_data[ data_size++ ] = 0;
			}
		}
		return( data_size );
	}
	if( property->value_type == PFF_TEST_IMAGE_FILETIME )
	{
		memory_copy(
		 value_data,
		 pff_test_image_filetime,
		 8 );

		return( 8 );
	}
	if( property->data != NULL )
	{
		data_size = property->data_size;

		if( data_size > value_data_size )
		{
			data_size = value_data_size;
		}
		memory_copy(
		 value_data,
		 property->data,
		 data_size );

		return( data_size );
	}
	if( ( property->value_type == PFF_TEST_IMAGE_INT64 )
	 || ( property->value_type == PFF_TEST_IMAGE_CURRENCY ) )
	{
		pff_test_image_set_value(
		 value_data,
		 property->value,
		 8 );

		return( 8 );
	}
	return( 0 );
}

size_t pff_test_image_get_fixed_value_size(
        uint16_t value_type )
{
	switch( value_type )
	{
		case PFF_TEST_IMAGE_BOOLEAN:
			return( 1 );

		case PFF_TEST_IMAGE_INT16:
			return( 2 );

		case PFF_TEST_IMAGE_DOUBLE:
		case PFF_TEST_IMAGE_CURRENCY:
		case PFF_TEST_IMAGE_APPTIME:
		case PFF_TEST_IMAGE_INT64:
		case PFF_TEST_IMAGE_FILETIME:
			return( 8 );

		default:
			break;
	}
	return( 4 );
}

/* Writes the heap as a table block
 * Returns the data identifier
 */
uint32_t pff_test_image_write_heap(
          pff_test_image_t *image,
          pff_test_image_heap_t *heap,
          uint32_t user_root_reference )
{
	size_t data_offset = 0;
	int value_index    = 0;

	pff_test_image_set_value(
	 &( heap->data[ 4 ] ),
	 user_root_reference,
	 4 );

	heap->offsets[ heap->number_of_values ] = (uint16_t) heap->data_size;

	data_offset = ( heap->data_size + 1 ) & ~( (size_t) 1 );

	pff_test_image_set_value(
	 heap->data,
	 data_offset,
	 2 );
	pff_test_image_set_value(
	 &( heap->data[ data_offset ] ),
	 heap->number_of_values,
	 2 );

	data_offset += 4;

	for( value_index = 0;
	     value_index <= heap->number_of_values;
	     value_index++ )
	{
		pff_test_image_set_value(
		 &( heap->data[ data_offset ] ),
		 heap->offsets[ value_index ],
		 2 );

		data_offset += 2;
	}
	return( pff_test_image_write_block(
	         image,
	         heap->data,
	         data_offset + 4,
	         0 ) );
}

/* Writes a property context (bc) table, the caller writes the local descriptors
 * Returns the data identifier
 */
uint32_t pff_test_image_write_property_context(
          pff_test_image_t *image,
          pff_test_image_heap_t *heap,
          const pff_test_image_property_t *properties,
          int number_of_properties )
{
	uint8_t b5_data[ 8 ]     = { 0xb5, 2, 6, 0, 0, 0, 0, 0 };
	uint8_t records[ PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_PROPERTIES * 8 ];
	uint8_t value_data[ 2304 ];
	int order[ PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_PROPERTIES ];

	const pff_test_image_property_t *property = NULL;
	size_t value_data_size                    = 0;
	uint32_t b5_reference                     = 0;
	uint32_t reference                        = 0;
	int property_index                        = 0;
	int sort_index                            = 0;

	pff_test_image_heap_initialize(
	 heap,
	 0xbc );

	b5_reference = pff_test_image_heap_add(
	                heap,
	                b5_data,
	                8 );

	/* The records are sorted by entry type
	 */
	for( property_index = 0;
	     property_index < number_of_properties;
	     property_index++ )
	{
		for( sort_index = property_index;
		     ( sort_index > 0 ) && ( properties[ order[ sort_index - 1 ] ].entry_type > properties[ property_index ].entry_type );
		     sort_index-- )
		{
			order[ sort_index ] = order[ sort_index - 1 ];
		}
		order[ sort_index ] = property_index;
	}
	for( property_index = 0;
	     property_index < number_of_properties;
	     property_index++ )
	{
		property = &( properties[ order[ property_index ] ] );

		switch( property->value_type )
		{
			case PFF_TEST_IMAGE_INT16:
			case PFF_TEST_IMAGE_INT32:
			case PFF_TEST_IMAGE_FLOAT:
			case PFF_TEST_IMAGE_ERROR:
			case PFF_TEST_IMAGE_BOOLEAN:
				reference = property->value;
				break;

			default:
				value_data_size = pff_test_image_get_value_data(
				                   property,
				                   value_data,
				                   sizeof( value_data ) );

				if( value_data_size == 0 )
				{
					reference = 0;
				}
				else if( value_data_size > 256 )
				{
					reference = pff_test_image_heap_add_external(
					             image,
					             heap,
					             value_data,
					             value_data_size );
				}
				else
				{
					reference = pff_test_image_heap_add(
					             heap,
					             value_data,
					             value_data_size );
				}
				break;
		}
		pff_test_image_set_value(
		 &( records[ property_index * 8 ] ),
		 property->entry_type,
		 2 );
		pff_test_image_set_value(
		 &( records[ ( property_index * 8 ) + 2 ] ),
		 property->value_type,
		 2 );
		pff_test_image_set_value(
		 &( records[ ( property_index * 8 ) + 4 ] ),
		 reference,
		 4 );
	}
	reference = pff_test_image_heap_add(
	             heap,
	             records,
	             (size_t) number_of_properties * 8 );

	pff_test_image_set_value(
	 &( heap->data[ heap->offsets[ ( b5_reference >> 5 ) - 1 ] + 4 ] ),
	 reference,
	 4 );

	return( pff_test_image_write_heap(
	         image,
	         heap,
	         b5_reference ) );
}

/* Writes a table context (7c) table
 * The first 2 columns are the row identifier (0x67f2) and row version (0x67f3)
 * values contains number_of_columns - 2 properties for every row
 * Returns the data identifier
 */
uint32_t pff_test_image_write_table_context(
          pff_test_image_t *image,
          pff_test_image_heap_t *heap,
          const pff_test_image_property_t *columns,
          int number_of_columns,
          const uint32_t *row_identifiers,
          const pff_test_image_property_t *values,
          int number_of_rows,
          uint8_t record_entries_level,
          int external_values )
{
	uint8_t branch_data[ 16 ];
	uint8_t b5_data[ 8 ] = { 0xb5, 4, 4, 0, 0, 0, 0, 0 };
	uint8_t header_data[ 22 + ( 32 * 8 ) ];
	uint8_t records[ 32 * 8 ];
	uint8_t rows_data[ 32 * 160 ];
	uint8_t value_data[ 256 ];
	size_t column_offsets[ 32 ];
	size_t column_sizes[ 32 ];
	size_t group_end_offsets[ 3 ];

	const pff_test_image_property_t *property = NULL;
	uint8_t *row_data                         = NULL;
	size_t existence_offset                   = 0;
	size_t row_offset                         = 0;
	size_t row_size                           = 0;
	size_t value_data_size                    = 0;
	uint32_t b5_reference                     = 0;
	uint32_t header_reference                 = 0;
	uint32_t reference                        = 0;
	uint32_t values_reference                 = 0;
	uint16_t entry_type                       = 0;
	uint16_t value_type                       = 0;
	int column_index                          = 0;
	int group_index                           = 0;
	int half_number_of_rows                   = 0;
	int row_index                             = 0;
	int total_number_of_columns               = number_of_columns + 2;

	pff_test_image_heap_initialize(
	 heap,
	 0x7c );

	memory_set(
	 header_data,
	 0,
	 sizeof( header_data ) );

	memory_set(
	 rows_data,
	 0,
	 sizeof( rows_data ) );

	/* The column definitions are stored in the heap value of the header
	 */
	header_reference = pff_test_image_heap_add(
	                    heap,
	                    header_data,
	                    22 + ( (size_t) total_number_of_columns * 8 ) );

	b5_reference = pff_test_image_heap_add(
	                heap,
	                b5_data,
	                8 );

	/* The values are grouped by size
	 */
	for( group_index = 0;
	     group_index < 3;
	     group_index++ )
	{
		for( column_index = 0;
		     column_index < total_number_of_columns;
		     column_index++ )
		{
			value_type = ( column_index < 2 ) ? PFF_TEST_IMAGE_INT32 : columns[ column_index - 2 ].value_type;

			column_sizes[ column_index ] = pff_test_image_get_fixed_value_size(
			                                value_type );

			if( ( ( group_index == 0 ) && ( column_sizes[ column_index ] >= 4 ) )
			 || ( ( group_index == 1 ) && ( column_sizes[ column_index ] == 2 ) )
			 || ( ( group_index == 2 ) && ( column_sizes[ column_index ] == 1 ) ) )
			{
				column_offsets[ column_index ] = row_size;
				row_size                      += column_sizes[ column_index ];
			}
		}
		group_end_offsets[ group_index ] = row_size;
	}
	existence_offset = row_size;
	row_size        += ( total_number_of_columns + 7 ) / 8;

	for( row_index = 0;
	     row_index < number_of_rows;
	     row_index++ )
	{
		row_data = &( rows_data[ row_offset ] );

		for( column_index = 0;
		     column_index < total_number_of_columns;
		     column_index++ )
		{
			if( column_index < 2 )
			{
				pff_test_image_set_value(
				 &( row_data[ column_offsets[ column_index ] ] ),
				 ( column_index == 0 ) ? row_identifiers[ row_index ] : 1,
				 4 );
			}
			else
			{
				property = &( values[ ( row_index * number_of_columns ) + column_index - 2 ] );

				if( column_sizes[ column_index ] < 4 )
				{
					pff_test_image_set_value(
					 &( row_data[ column_offsets[ column_index ] ] ),
					 property->value,
					 column_sizes[ column_index ] );
				}
				else if( ( property->value_type == PFF_TEST_IMAGE_INT32 )
				      || ( property->value_type == PFF_TEST_IMAGE_ERROR )
				      || ( property->value_type == PFF_TEST_IMAGE_FLOAT ) )
				{
					pff_test_image_set_value(
					 &( row_data[ column_offsets[ column_index ] ] ),
					 property->value,
					 4 );
				}
				else
				{
					value_data_size = pff_test_image_get_value_data(
					                   property,
					                   value_data,
					                   sizeof( value_data ) );

					if( column_sizes[ column_index ] == 8 )
					{
						memory_copy(
						 &( row_data[ column_offsets[ column_index ] ] ),
						 value_data,
						 8 );
					}
					else if( value_data_size > 0 )
					{
						reference = pff_test_image_heap_add(
						             heap,
						             value_data,
						             value_data_size );

						pff_test_image_set_value(
						 &( row_data[ column_offsets[ column_index ] ] ),
						 reference,
						 4 );
					}
				}
			}
			row_data[ existence_offset + ( column_index / 8 ) ] |= (uint8_t) ( 0x80 >> ( column_index % 8 ) );
		}
		pff_test_image_set_value(
		 &( records[ row_index * 8 ] ),
		 row_identifiers[ row_index ],
		 4 );
		pff_test_image_set_value(
		 &( records[ ( row_index * 8 ) + 4 ] ),
		 row_index,
		 4 );

		row_offset += row_size;
	}
	if( number_of_rows > 0 )
	{
		if( external_values != 0 )
		{
			values_reference = pff_test_image_heap_add_external(
			                    image,
			                    heap,
			                    rows_data,
			                    row_offset );
		}
		else
		{
			values_reference = pff_test_image_heap_add(
			                    heap,
			                    rows_data,
			                    row_offset );
		}
		if( record_entries_level == 0 )
		{
			reference = pff_test_image_heap_add(
			             heap,
			             records,
			             (size_t) number_of_rows * 8 );
		}
		else
		{
			/* A branch with 2 entries that consist of the first key and a reference
			 */
			half_number_of_rows = number_of_rows / 2;

			memory_copy(
			 branch_data,
			 records,
			 4 );
			pff_test_image_set_value(
			 &( branch_data[ 4 ] ),
			 pff_test_image_heap_add(
			  heap,
			  records,
			  (size_t) half_number_of_rows * 8 ),
			 4 );
			memory_copy(
			 &( branch_data[ 8 ] ),
			 &( records[ half_number_of_rows * 8 ] ),
			 4 );
			pff_test_image_set_value(
			 &( branch_data[ 12 ] ),
			 pff_test_image_heap_add(
			  heap,
			  &( records[ half_number_of_rows * 8 ] ),
			  (size_t) ( number_of_rows - half_number_of_rows ) * 8 ),
			 4 );

			reference = pff_test_image_heap_add(
			             heap,
			             branch_data,
			             16 );
		}
		pff_test_image_set_value(
		 &( heap->data[ heap->offsets[ ( b5_reference >> 5 ) - 1 ] + 4 ] ),
		 reference,
		 4 );

		heap->data[ heap->offsets[ ( b5_reference >> 5 ) - 1 ] + 3 ] = record_entries_level;
	}
	header_data[ 0 ] = 0x7c;
	header_data[ 1 ] = (uint8_t) total_number_of_columns;

	for( group_index = 0;
	     group_index < 3;
	     group_index++ )
	{
		pff_test_image_set_value(
		 &( header_data[ 2 + ( group_index * 2 ) ] ),
		 group_end_offsets[ group_index ],
		 2 );
	}
	pff_test_image_set_value(
	 &( header_data[ 8 ] ),
	 row_size,
	 2 );
	pff_test_image_set_value(
	 &( header_data[ 10 ] ),
	 b5_reference,
	 4 );
	pff_test_image_set_value(
	 &( header_data[ 14 ] ),
	 values_reference,
	 4 );

	for( column_index = 0;
	     column_index < total_number_of_columns;
	     column_index++ )
	{
		entry_type = ( column_index == 0 ) ? 0x67f2 : 0x67f3;
		value_type = PFF_TEST_IMAGE_INT32;

		if( column_index >= 2 )
		{
			entry_type = columns[ column_index - 2 ].entry_type;
			value_type = columns[ column_index - 2 ].value_type;
		}
		pff_test_image_set_value(
		 &( header_data[ 22 + ( column_index * 8 ) ] ),
		 value_type,
		 2 );
		pff_test_image_set_value(
		 &( header_data[ 24 + ( column_index * 8 ) ] ),
		 entry_type,
		 2 );
		pff_test_image_set_value(
		 &( header_data[ 26 + ( column_index * 8 ) ] ),
		 column_offsets[ column_index ],
		 2 );

		header_data[ 28 + ( column_index * 8 ) ] = (uint8_t) column_sizes[ column_index ];
		header_data[ 29 + ( column_index * 8 ) ] = (uint8_t) column_index;
	}
	memory_copy(
	 &( heap->data[ heap->offsets[ ( header_reference >> 5 ) - 1 ] ] ),
	 header_data,
	 22 + ( (size_t) total_number_of_columns * 8 ) );

	return( pff_test_image_write_heap(
	         image,
	         heap,
	         header_reference ) );
}

void pff_test_image_add_descriptor(
      pff_test_image_t *image,
      uint32_t identifier,
      uint32_t data_identifier,
      uint32_t local_descriptors_identifier,
      uint32_t parent_identifier )
{
	int entry_index = 0;

	if( image->number_of_descriptors_index_entries >= PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_ENTRIES )
	{
		return;
	}
	/* The entries are sorted by identifier
	 */
	for( entry_index = image->number_of_descriptors_index_entries;
	     ( entry_index > 0 ) && ( image->descriptors_index[ entry_index - 1 ].identifier > identifier );
	     entry_index-- )
	{
		image->descriptors_index[ entry_index ] = image->descriptors_index[ entry_index - 1 ];
	}
	image->descriptors_index[ entry_index ].identifier        = identifier;
	image->descriptors_index[ entry_index ].value             = data_identifier;
	image->descriptors_index[ entry_index ].sub_value         = local_descriptors_identifier;
	image->descriptors_index[ entry_index ].parent_identifier = parent_identifier;

	image->number_of_descriptors_index_entries++;
}

/* Writes a descriptor with a property context table
 */
void pff_test_image_add_property_item(
      pff_test_image_t *image,
      uint32_t identifier,
      uint32_t parent_identifier,
      const pff_test_image_property_t *properties,
      int number_of_properties )
{
	pff_test_image_heap_t heap;

	uint32_t data_identifier  = 0;
	uint32_t local_identifier = 0;

	data_identifier = pff_test_image_write_property_context(
	                   image,
	                   &heap,
	                   properties,
	                   number_of_properties );

	local_identifier = pff_test_image_write_local_descriptors(
	                    image,
	                    heap.sub_nodes,
	                    heap.number_of_sub_nodes );

	pff_test_image_add_descriptor(
	 image,
	 identifier,
	 data_identifier,
	 local_identifier,
	 parent_identifier );
}

/* Writes the hierarchy, contents or associated contents table of a folder
 */
void pff_test_image_add_folder_table(
      pff_test_image_t *image,
      uint32_t identifier,
      const uint32_t *row_identifiers,
      const char **names,
      int number_of_rows )
{
	pff_test_image_property_t columns[ 2 ] = {
		{ 0x3001, PFF_TEST_IMAGE_UNICODE, 0, NULL, 0 },
		{ 0x0037, PFF_TEST_IMAGE_UNICODE, 0, NULL, 0 } };

	pff_test_image_property_t values[ 2 * PFF_TEST_IMAGE_NUMBER_OF_MESSAGES ];

	pff_test_image_heap_t heap;

	uint32_t data_identifier = 0;
	int row_index            = 0;

	for( row_index = 0;
	     row_index < number_of_rows;
	     row_index++ )
	{
		/* The same name is used for the display name and subject columns
		 */
		values[ row_index * 2 ]              = columns[ 0 ];
		values[ row_index * 2 ].data         = names[ row_index ];
		values[ ( row_index * 2 ) + 1 ]      = columns[ 1 ];
		values[ ( row_index * 2 ) + 1 ].data = names[ row_index ];
	}
	data_identifier = pff_test_image_write_table_context(
	                   image,
	                   &heap,
	                   columns,
	                   2,
	                   row_identifiers,
	                   values,
	                   number_of_rows,
	                   0,
	                   0 );

	pff_test_image_add_descriptor(
	 image,
	 identifier,
	 data_identifier,
	 0,
	 0 );
}

void pff_test_image_add_folder(
      pff_test_image_t *image,
      uint32_t identifier,
      uint32_t parent_identifier,
      const char *name,
      const char *container_class,
      const uint32_t *sub_folder_identifiers,
      const char **sub_folder_names,
      int number_of_sub_folders,
      const uint32_t *message_identifiers,
      const char **message_subjects,
      int number_of_messages,
      const uint32_t *associated_content_identifiers,
      const char **associated_content_subjects,
      int number_of_associated_contents )
{
	pff_test_image_property_t properties[ 5 ] = {
		{ 0x3001, PFF_TEST_IMAGE_UNICODE, 0, NULL, 0 },
		{ 0x3602, PFF_TEST_IMAGE_INT32, 0, NULL, 0 },
		{ 0x3603, PFF_TEST_IMAGE_INT32, 0, NULL, 0 },
		{ 0x360a, PFF_TEST_IMAGE_BOOLEAN, 0, NULL, 0 },
		{ 0x3613, PFF_TEST_IMAGE_UNICODE, 0, NULL, 0 } };

	properties[ 0 ].data  = name;
	properties[ 1 ].value = (uint32_t) number_of_messages;
	properties[ 3 ].value = ( number_of_sub_folders > 0 ) ? 1 : 0;
	properties[ 4 ].data  = container_class;

	pff_test_image_add_property_item(
	 image,
	 identifier,
	 parent_identifier,
	 properties,
	 ( container_class != NULL ) ? 5 : 4 );

	identifier &= ~( (uint32_t) 0x1f );

	pff_test_image_add_folder_table(
	 image,
	 identifier | 0x0d,
	 sub_folder_identifiers,
	 sub_folder_names,
	 number_of_sub_folders );

	pff_test_image_add_folder_table(
	 image,
	 identifier | 0x0e,
	 message_identifiers,
	 message_subjects,
	 number_of_messages );

	pff_test_image_add_folder_table(
	 image,
	 identifier | 0x0f,
	 associated_content_identifiers,
	 associated_content_subjects,
	 number_of_associated_contents );
}

/* Adds the unknowns (1718) table to the local descriptors of a folder
 */
void pff_test_image_add_unknowns(
      pff_test_image_t *image,
      uint32_t identifier )
{
	pff_test_image_property_t columns[ 1 ] = {
		{ 0x0037, PFF_TEST_IMAGE_UNICODE, 0, "unknown", 0 } };

	uint32_t row_identifiers[ 1 ] = { PFF_TEST_IMAGE_IDENTIFIER_ASSOCIATED_CONTENT };

	pff_test_image_index_entry_t sub_node;
	pff_test_image_heap_t heap;

	int entry_index = 0;

	sub_node.identifier        = 0x06b6;
	sub_node.value             = pff_test_image_write_table_context(
	                              image,
	                              &heap,
	                              columns,
	                              1,
	                              row_identifiers,
	                              columns,
	                              1,
	                              0,
	                              0 );
	sub_node.sub_value         = 0;
	sub_node.parent_identifier = 0;

	for( entry_index = 0;
	     entry_index < image->number_of_descriptors_index_entries;
	     entry_index++ )
	{
		if( image->descriptors_index[ entry_index ].identifier == identifier )
		{
			image->descriptors_index[ entry_index ].sub_value = pff_test_image_write_local_descriptors(
			                                                     image,
			                                                     &sub_node,
			                                                     1 );
		}
	}
}

/* Writes a recipients table
 */
uint32_t pff_test_image_write_recipients(
          pff_test_image_t *image )
{
	pff_test_image_property_t columns[ 10 ] = {
		{ 0x0c15, PFF_TEST_IMAGE_INT32, 0, NULL, 0 },
		{ 0x3001, PFF_TEST_IMAGE_UNICODE, 0, "Recipient name", 0 },
		{ 0x3002, PFF_TEST_IMAGE_UNICODE, 0, "SMTP", 0 },
		{ 0x3003, PFF_TEST_IMAGE_UNICODE, 0, "to@example.com", 0 },
		{ 0x0ff9, PFF_TEST_IMAGE_BINARY, 0, "\x01\x02", 2 },
		{ 0x39fe, PFF_TEST_IMAGE_UNICODE, 0, "smtp@example.com", 0 },
		{ 0x5ff6, PFF_TEST_IMAGE_UNICODE, 0, "Display name", 0 },
		{ 0x3a00, PFF_TEST_IMAGE_UNICODE, 0, "account", 0 },
		{ 0x0e0f, PFF_TEST_IMAGE_BOOLEAN, 1, NULL, 0 },
		{ 0x3900, PFF_TEST_IMAGE_INT32, 0, NULL, 0 } };

	/* To, CC, BCC, originator and an unsupported recipient type
	 */
	uint32_t recipient_types[ PFF_TEST_IMAGE_NUMBER_OF_RECIPIENTS ] = { 1, 2, 3, 0, 9 };
	uint32_t row_identifiers[ PFF_TEST_IMAGE_NUMBER_OF_RECIPIENTS ] = { 1, 2, 3, 4, 5 };

	pff_test_image_property_t values[ PFF_TEST_IMAGE_NUMBER_OF_RECIPIENTS * 10 ];

	pff_test_image_heap_t heap;

	int column_index = 0;
	int row_index    = 0;

	for( row_index = 0;
	     row_index < PFF_TEST_IMAGE_NUMBER_OF_RECIPIENTS;
	     row_index++ )
	{
		for( column_index = 0;
		     column_index < 10;
		     column_index++ )
		{
			values[ ( row_index * 10 ) + column_index ] = columns[ column_index ];
		}
		values[ row_index * 10 ].value = recipient_types[ row_index ];
	}
	return( pff_test_image_write_table_context(
	         image,
	         &heap,
	         columns,
	         10,
	         row_identifiers,
	         values,
	         PFF_TEST_IMAGE_NUMBER_OF_RECIPIENTS,
	         ( ( image->flags & PFF_TEST_IMAGE_FLAG_RECORD_ENTRIES_TREE ) != 0 ) ? 1 : 0,
	         0 ) );
}

void pff_test_image_set_property(
      pff_test_image_property_t *properties,
      int *number_of_properties,
      uint16_t entry_type,
      uint16_t value_type,
      uint32_t value,
      const void *data,
      size_t data_size )
{
	int property_index = 0;

	/* Replace an existing property with the same entry type
	 */
	for( property_index = 0;
	     property_index < *number_of_properties;
	     property_index++ )
	{
		if( properties[ property_index ].entry_type == entry_type )
		{
			break;
		}
	}
	if( property_index >= PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_PROPERTIES )
	{
		return;
	}
	properties[ property_index ].entry_type = entry_type;
	properties[ property_index ].value_type = value_type;
	properties[ property_index ].value      = value;
	properties[ property_index ].data       = data;
	properties[ property_index ].data_size  = data_size;

	if( property_index == *number_of_properties )
	{
		*number_of_properties += 1;
	}
}

void pff_test_image_set_properties(
      pff_test_image_property_t *properties,
      int *number_of_properties,
      const pff_test_image_property_t *new_properties,
      int number_of_new_properties )
{
	int property_index = 0;

	for( property_index = 0;
	     property_index < number_of_new_properties;
	     property_index++ )
	{
		pff_test_image_set_property(
		 properties,
		 number_of_properties,
		 new_properties[ property_index ].entry_type,
		 new_properties[ property_index ].value_type,
		 new_properties[ property_index ].value,
		 new_properties[ property_index ].data,
		 new_properties[ property_index ].data_size );
	}
}

/* The property values of types that are not used by a specific item
 */
void pff_test_image_set_value_type_properties(
      pff_test_image_property_t *properties,
      int *number_of_properties )
{
	static const uint8_t float_data[ 8 ] = {
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf8, 0x3f };
	static const uint8_t guid_data[ 16 ] = {
		0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f };
	static const uint8_t multi_integer_data[ 8 ] = {
		0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00 };
	/* Number of values: 2, offsets: 12 and 14, values: "a\0" and "bc"
	 */
	static const uint8_t multi_ascii_data[ 16 ] = {
		0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x0e, 0x00, 0x00, 0x00, 'a', 0, 'b', 'c' };
	/* Number of values: 2, offsets: 12 and 16, values: "a" and "bc"
	 */
	static const uint8_t multi_unicode_data[ 22 ] = {
		0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 'a', 0, 0, 0, 'b', 0, 'c', 0, 0, 0 };

	static const pff_test_image_property_t value_type_properties[ 20 ] = {
		{ 0x6000, PFF_TEST_IMAGE_INT16, 5, NULL, 0 },
		{ 0x6001, PFF_TEST_IMAGE_INT64, 6, NULL, 0 },
		{ 0x6002, PFF_TEST_IMAGE_DOUBLE, 0, float_data, 8 },
		{ 0x6003, PFF_TEST_IMAGE_FLOAT, 0x3fc00000UL, NULL, 0 },
		{ 0x6004, PFF_TEST_IMAGE_CURRENCY, 100, NULL, 0 },
		{ 0x6005, PFF_TEST_IMAGE_APPTIME, 0, float_data, 8 },
		{ 0x6006, PFF_TEST_IMAGE_ERROR, 4, NULL, 0 },
		{ 0x6007, PFF_TEST_IMAGE_GUID, 0, guid_data, 16 },
		{ 0x6008, PFF_TEST_IMAGE_ASCII, 0, "ascii", 0 },
		{ 0x6009, PFF_TEST_IMAGE_MULTI_VALUE | PFF_TEST_IMAGE_INT32, 0, multi_integer_data, 8 },
		{ 0x600a, PFF_TEST_IMAGE_MULTI_VALUE | PFF_TEST_IMAGE_ASCII, 0, multi_ascii_data, 16 },
		{ 0x600b, PFF_TEST_IMAGE_MULTI_VALUE | PFF_TEST_IMAGE_BINARY, 0, multi_ascii_data, 16 },
		{ 0x600c, PFF_TEST_IMAGE_MULTI_VALUE | PFF_TEST_IMAGE_FILETIME, 0, pff_test_image_filetime, 8 },
		{ 0x600d, PFF_TEST_IMAGE_MULTI_VALUE | PFF_TEST_IMAGE_UNICODE, 0, multi_unicode_data, 22 },
		{ 0x600e, PFF_TEST_IMAGE_BINARY, 0, "\x01", 1 },
		{ 0x600f, PFF_TEST_IMAGE_BINARY, 0, NULL, 0 },
		{ 0x6010, PFF_TEST_IMAGE_BOOLEAN, 1, NULL, 0 },
		/* Named properties, see the name to id map
		 */
		{ 0x8000, PFF_TEST_IMAGE_INT32, 7, NULL, 0 },
		{ 0x8001, PFF_TEST_IMAGE_MULTI_VALUE | PFF_TEST_IMAGE_UNICODE, 0, multi_unicode_data, 22 },
		{ 0x8002, PFF_TEST_IMAGE_INT32, 9, NULL, 0 } };

	pff_test_image_set_properties(
	 properties,
	 number_of_properties,
	 value_type_properties,
	 20 );
}

void pff_test_image_set_message_properties(
      pff_test_image_property_t *properties,
      int *number_of_properties,
      const char *message_class,
      int has_body )
{
	static const uint8_t conversation_index[ 22 ] = {
		0x01, 0x01, 0xd0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
	/* LZFu header followed by the literals: "{\rtf1 body}" and an end-of-string character
	 */
	static const uint8_t rtf_body[ 31 ] = {
		0x1b, 0x00, 0x00, 0x00, 0x0b, 0x00, 0x00, 0x00, 'L', 'Z', 'F', 'u', 0xa8, 0x73, 0x96, 0xde,
		0x00, '{', '\\', 'r', 't', 'f', '1', ' ', 'b', 0x00, 'o', 'd', 'y', '}', 0 };

	static const pff_test_image_property_t message_properties[ 21 ] = {
		{ 0x0017, PFF_TEST_IMAGE_INT32, 2, NULL, 0 },
		{ 0x0026, PFF_TEST_IMAGE_INT32, 1, NULL, 0 },
		{ 0x0036, PFF_TEST_IMAGE_INT32, 3, NULL, 0 },
		{ 0x0037, PFF_TEST_IMAGE_UNICODE, 0, "\x01\x05Re: Test subject", 0 },
		{ 0x0039, PFF_TEST_IMAGE_FILETIME, 0, NULL, 0 },
		{ 0x0042, PFF_TEST_IMAGE_UNICODE, 0, "Representing name", 0 },
		{ 0x0064, PFF_TEST_IMAGE_UNICODE, 0, "SMTP", 0 },
		{ 0x0065, PFF_TEST_IMAGE_UNICODE, 0, "representing@example.com", 0 },
		{ 0x0070, PFF_TEST_IMAGE_UNICODE, 0, "Test topic", 0 },
		{ 0x0071, PFF_TEST_IMAGE_BINARY, 0, conversation_index, 22 },
		{ 0x0c1a, PFF_TEST_IMAGE_UNICODE, 0, "Sender name", 0 },
		{ 0x0c1e, PFF_TEST_IMAGE_UNICODE, 0, "SMTP", 0 },
		{ 0x0c1f, PFF_TEST_IMAGE_UNICODE, 0, "sender@example.com", 0 },
		{ 0x0e04, PFF_TEST_IMAGE_UNICODE, 0, "to@example.com", 0 },
		{ 0x0e06, PFF_TEST_IMAGE_FILETIME, 0, NULL, 0 },
		{ 0x0e07, PFF_TEST_IMAGE_INT32, 1, NULL, 0 },
		{ 0x0e08, PFF_TEST_IMAGE_INT32, 1234, NULL, 0 },
		{ 0x1035, PFF_TEST_IMAGE_UNICODE, 0, "<identifier@example.com>", 0 },
		{ 0x3001, PFF_TEST_IMAGE_UNICODE, 0, "Display name", 0 },
		{ 0x3007, PFF_TEST_IMAGE_FILETIME, 0, NULL, 0 },
		{ 0x3008, PFF_TEST_IMAGE_FILETIME, 0, NULL, 0 } };

	static const pff_test_image_property_t body_properties[ 4 ] = {
		{ 0x007d, PFF_TEST_IMAGE_UNICODE, 0, "Subject: Test subject\r\n\r\n", 0 },
		{ 0x1000, PFF_TEST_IMAGE_UNICODE, 0, "Plain body\r\n", 0 },
		{ 0x1009, PFF_TEST_IMAGE_BINARY, 0, rtf_body, 31 },
		{ 0x1013, PFF_TEST_IMAGE_BINARY, 0, "<html></html>", 13 } };

	pff_test_image_set_property(
	 properties,
	 number_of_properties,
	 0x001a,
	 PFF_TEST_IMAGE_UNICODE,
	 0,
	 message_class,
	 0 );
	pff_test_image_set_properties(
	 properties,
	 number_of_properties,
	 message_properties,
	 21 );

	if( has_body != 0 )
	{
		pff_test_image_set_properties(
		 properties,
		 number_of_properties,
		 body_properties,
		 4 );
	}
}

/* Writes an attachment object and adds it to the sub nodes of a message
 */
void pff_test_image_add_attachment(
      pff_test_image_t *image,
      pff_test_image_heap_t *message_heap,
      uint32_t identifier,
      uint32_t method,
      const char *filename,
      const uint8_t *data,
      size_t data_size,
      uint32_t embedded_data_identifier,
      uint32_t embedded_local_identifier )
{
	pff_test_image_property_t properties[ 10 ];
	pff_test_image_heap_t heap;

	/* The object value refers to a local descriptor and contains the size
	 */
	static const uint8_t object_data[ 8 ] = {
		0x84, 0x03, 0x20, 0x00, 0x64, 0x00, 0x00, 0x00 };

	uint32_t data_identifier  = 0;
	uint32_t local_identifier = 0;
	int number_of_properties  = 0;

	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x0e20,
	 PFF_TEST_IMAGE_INT32,
	 (uint32_t) data_size,
	 NULL,
	 0 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x3705,
	 PFF_TEST_IMAGE_INT32,
	 method,
	 NULL,
	 0 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x3704,
	 PFF_TEST_IMAGE_UNICODE,
	 0,
	 filename,
	 0 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x3707,
	 PFF_TEST_IMAGE_UNICODE,
	 0,
	 filename,
	 0 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x370b,
	 PFF_TEST_IMAGE_INT32,
	 0xffffffffUL,
	 NULL,
	 0 );

	if( data != NULL )
	{
		pff_test_image_set_property(
		 properties,
		 &number_of_properties,
		 0x3701,
		 PFF_TEST_IMAGE_BINARY,
		 0,
		 data,
		 data_size );
	}
	if( embedded_data_identifier != 0 )
	{
		pff_test_image_set_property(
		 properties,
		 &number_of_properties,
		 0x3701,
		 PFF_TEST_IMAGE_OBJECT,
		 0,
		 object_data,
		 8 );
	}
	if( method == 2 )
	{
		pff_test_image_set_property(
		 properties,
		 &number_of_properties,
		 0x370d,
		 PFF_TEST_IMAGE_UNICODE,
		 0,
		 "c:\\reference.txt",
		 0 );
	}
	data_identifier = pff_test_image_write_property_context(
	                   image,
	                   &heap,
	                   properties,
	                   number_of_properties );

	if( embedded_data_identifier != 0 )
	{
		pff_test_image_heap_add_sub_node(
		 &heap,
		 0x00200384UL,
		 embedded_data_identifier,
		 embedded_local_identifier );
	}
	local_identifier = pff_test_image_write_local_descriptors(
	                    image,
	                    heap.sub_nodes,
	                    heap.number_of_sub_nodes );

	pff_test_image_heap_add_sub_node(
	 message_heap,
	 identifier,
	 data_identifier,
	 local_identifier );
}

/* Writes the attachments of a message and adds them to the sub nodes of the message
 */
void pff_test_image_add_attachments(
      pff_test_image_t *image,
      pff_test_image_heap_t *message_heap )
{
	pff_test_image_property_t columns[ 4 ] = {
		{ 0x0e20, PFF_TEST_IMAGE_INT32, 10, NULL, 0 },
		{ 0x3704, PFF_TEST_IMAGE_UNICODE, 0, "attachment", 0 },
		{ 0x3705, PFF_TEST_IMAGE_INT32, 1, NULL, 0 },
		{ 0x370b, PFF_TEST_IMAGE_INT32, 0xffffffffUL, NULL, 0 } };

	pff_test_image_property_t values[ PFF_TEST_IMAGE_NUMBER_OF_ATTACHMENTS * 4 ];
	pff_test_image_property_t properties[ 4 ];
	uint32_t row_identifiers[ PFF_TEST_IMAGE_NUMBER_OF_ATTACHMENTS ] = {
		0x8025, 0x8045, 0x8065, 0x8085, 0x80a5 };
	uint32_t methods[ PFF_TEST_IMAGE_NUMBER_OF_ATTACHMENTS ] = { 1, 5, 2, 1, 6 };
	uint8_t large_data[ 2048 ];

	pff_test_image_heap_t heap;

	uint32_t data_identifier  = 0;
	uint32_t local_identifier = 0;
	int column_index          = 0;
	int number_of_properties  = 0;
	int row_index             = 0;
	size_t data_index         = 0;

	for( data_index = 0;
	     data_index < 2048;
	     data_index++ )
	{
		large_data[ data_index ] = (uint8_t) data_index;
	}
	/* The embedded message
	 */
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x001a,
	 PFF_TEST_IMAGE_UNICODE,
	 0,
	 "IPM.Note",
	 0 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x0037,
	 PFF_TEST_IMAGE_UNICODE,
	 0,
	 "Embedded",
	 0 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x1000,
	 PFF_TEST_IMAGE_UNICODE,
	 0,
	 "embedded body",
	 0 );

	data_identifier = pff_test_image_write_property_context(
	                   image,
	                   &heap,
	                   properties,
	                   number_of_properties );

	pff_test_image_heap_add_sub_node(
	 &heap,
	 0x0692,
	 pff_test_image_write_recipients(
	  image ),
	 0 );

	local_identifier = pff_test_image_write_local_descriptors(
	                    image,
	                    heap.sub_nodes,
	                    heap.number_of_sub_nodes );

	pff_test_image_add_attachment(
	 image,
	 message_heap,
	 row_identifiers[ 0 ],
	 1,
	 "small.txt",
	 (const uint8_t *) "attached data",
	 13,
	 0,
	 0 );
	pff_test_image_add_attachment(
	 image,
	 message_heap,
	 row_identifiers[ 1 ],
	 5,
	 "embedded",
	 NULL,
	 0,
	 data_identifier,
	 local_identifier );
	pff_test_image_add_attachment(
	 image,
	 message_heap,
	 row_identifiers[ 2 ],
	 2,
	 "reference.txt",
	 NULL,
	 0,
	 0,
	 0 );
	pff_test_image_add_attachment(
	 image,
	 message_heap,
	 row_identifiers[ 3 ],
	 1,
	 "large/..\\file:name",
	 large_data,
	 2048,
	 0,
	 0 );
	pff_test_image_add_attachment(
	 image,
	 message_heap,
	 row_identifiers[ 4 ],
	 6,
	 "ole",
	 (const uint8_t *) "OLE data",
	 8,
	 0,
	 0 );

	for( row_index = 0;
	     row_index < PFF_TEST_IMAGE_NUMBER_OF_ATTACHMENTS;
	     row_index++ )
	{
		for( column_index = 0;
		     column_index < 4;
		     column_index++ )
		{
			values[ ( row_index * 4 ) + column_index ] = columns[ column_index ];
		}
		values[ ( row_index * 4 ) + 2 ].value = methods[ row_index ];
	}
	/* The values of the rows are stored outside of the attachments table
	 */
	data_identifier = pff_test_image_write_table_context(
	                   image,
	                   &heap,
	                   columns,
	                   4,
	                   row_identifiers,
	                   values,
	                   PFF_TEST_IMAGE_NUMBER_OF_ATTACHMENTS,
	                   0,
	                   1 );

	local_identifier = pff_test_image_write_local_descriptors(
	                    image,
	                    heap.sub_nodes,
	                    heap.number_of_sub_nodes );

	pff_test_image_heap_add_sub_node(
	 message_heap,
	 0x0671,
	 data_identifier,
	 local_identifier );
}

/* Writes the items of the image
 */
void pff_test_image_write_items(
      pff_test_image_t *image )
{
	static const char *message_classes[ PFF_TEST_IMAGE_NUMBER_OF_MESSAGES ] = {
		"IPM.Note", "IPM.Note", "IPM.Appointment", "IPM.Contact", "IPM.DistList", "IPM.StickyNote",
		"IPM.Activity", "IPM.Post", "IPM.Task", "IPM.Schedule.Meeting.Request", "IPM.Document",
		"IPM.Note.SMIME", "IPM.Conflict.Message", "IPM.Configuration", "IPM.Fax", "IPM.TaskRequest",
		"Something.Else" };

	static const uint8_t entry_identifier_data[ 16 ] = {
		0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a, 0x5a };

	/* Class identifiers of the name to id map: 1
	 */
	static const uint8_t class_identifiers_data[ 16 ] = {
		0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f };

	/* Numeric MAPI entry, string public strings entry and numeric entry of the first class identifier
	 */
	static const uint8_t name_to_id_entries_data[ 24 ] = {
		0x54, 0x85, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0x01, 0x00,
		0x05, 0x80, 0x00, 0x00, 0x06, 0x00, 0x02, 0x00 };

	static const uint8_t name_to_id_strings_data[ 20 ] = {
		0x10, 0x00, 0x00, 0x00, 'K', 0, 'e', 0, 'y', 0, 'w', 0, 'o', 0, 'r', 0, 'd', 0, 's', 0 };

	pff_test_image_property_t properties[ PFF_TEST_IMAGE_MAXIMUM_NUMBER_OF_PROPERTIES ];
	uint8_t entry_identifiers[ 3 ][ 24 ];
	uint32_t message_identifiers[ PFF_TEST_IMAGE_NUMBER_OF_MESSAGES ];
	uint32_t root_sub_folders[ 2 ]      = { PFF_TEST_IMAGE_IDENTIFIER_SUBTREE_FOLDER, PFF_TEST_IMAGE_IDENTIFIER_SEARCH_FOLDER };
	uint32_t subtree_sub_folders[ 2 ]   = { PFF_TEST_IMAGE_IDENTIFIER_INBOX_FOLDER, PFF_TEST_IMAGE_IDENTIFIER_DELETED_FOLDER };
	uint32_t associated_contents[ 1 ]   = { PFF_TEST_IMAGE_IDENTIFIER_ASSOCIATED_CONTENT };
	uint32_t entry_item_identifiers[ 3 ] = {
		PFF_TEST_IMAGE_IDENTIFIER_SUBTREE_FOLDER, PFF_TEST_IMAGE_IDENTIFIER_DELETED_FOLDER, PFF_TEST_IMAGE_IDENTIFIER_SEARCH_FOLDER };

	static const char *root_sub_folder_names[ 2 ]    = { "Top of Personal Folders", "Search Root" };
	static const char *subtree_sub_folder_names[ 2 ] = { "Inbox", "Deleted Items" };
	static const char *associated_content_names[ 1 ] = { "Test subject" };

	const char *message_subjects[ PFF_TEST_IMAGE_NUMBER_OF_MESSAGES ];

	pff_test_image_heap_t heap;

	uint32_t data_identifier = 0;
	uint32_t identifier      = 0;
	int entry_index          = 0;
	int message_index        = 0;
	int number_of_properties = 0;

	/* Message store
	 */
	for( entry_index = 0;
	     entry_index < 3;
	     entry_index++ )
	{
		memory_set(
		 entry_identifiers[ entry_index ],
		 0,
		 4 );
		memory_copy(
		 &( entry_identifiers[ entry_index ][ 4 ] ),
		 entry_identifier_data,
		 16 );
		pff_test_image_set_value(
		 &( entry_identifiers[ entry_index ][ 20 ] ),
		 entry_item_identifiers[ entry_index ],
		 4 );
	}
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x0ff9,
	 PFF_TEST_IMAGE_BINARY,
	 0,
	 entry_identifier_data,
	 16 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x3001,
	 PFF_TEST_IMAGE_UNICODE,
	 0,
	 "Personal Folders",
	 0 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x35df,
	 PFF_TEST_IMAGE_INT32,
	 0x89,
	 NULL,
	 0 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x35e0,
	 PFF_TEST_IMAGE_BINARY,
	 0,
	 entry_identifiers[ 0 ],
	 24 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x35e3,
	 PFF_TEST_IMAGE_BINARY,
	 0,
	 entry_identifiers[ 1 ],
	 24 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x35e7,
	 PFF_TEST_IMAGE_BINARY,
	 0,
	 entry_identifiers[ 2 ],
	 24 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x67ff,
	 PFF_TEST_IMAGE_INT32,
	 0x12345678UL,
	 NULL,
	 0 );

	pff_test_image_add_property_item(
	 image,
	 0x21,
	 0,
	 properties,
	 number_of_properties );

	/* Name to id map
	 */
	number_of_properties = 0;

	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x0001,
	 PFF_TEST_IMAGE_INT32,
	 251,
	 NULL,
	 0 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x0002,
	 PFF_TEST_IMAGE_BINARY,
	 0,
	 class_identifiers_data,
	 16 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x0003,
	 PFF_TEST_IMAGE_BINARY,
	 0,
	 name_to_id_entries_data,
	 24 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x0004,
	 PFF_TEST_IMAGE_BINARY,
	 0,
	 name_to_id_strings_data,
	 20 );

	pff_test_image_add_property_item(
	 image,
	 0x61,
	 0,
	 properties,
	 number_of_properties );

	/* Folders
	 */
	for( message_index = 0;
	     message_index < PFF_TEST_IMAGE_NUMBER_OF_MESSAGES;
	     message_index++ )
	{
		message_identifiers[ message_index ] = PFF_TEST_IMAGE_IDENTIFIER_FIRST_MESSAGE + ( (uint32_t) message_index * 0x20 );
		message_subjects[ message_index ]    = ( message_index == 1 ) ? "plain" : "Test subject";
	}
	pff_test_image_add_folder(
	 image,
	 PFF_TEST_IMAGE_IDENTIFIER_ROOT_FOLDER,
	 PFF_TEST_IMAGE_IDENTIFIER_ROOT_FOLDER,
	 "",
	 NULL,
	 root_sub_folders,
	 root_sub_folder_names,
	 2,
	 NULL,
	 NULL,
	 0,
	 NULL,
	 NULL,
	 0 );
	pff_test_image_add_folder(
	 image,
	 PFF_TEST_IMAGE_IDENTIFIER_SUBTREE_FOLDER,
	 PFF_TEST_IMAGE_IDENTIFIER_ROOT_FOLDER,
	 "Top of Personal Folders",
	 NULL,
	 subtree_sub_folders,
	 subtree_sub_folder_names,
	 2,
	 NULL,
	 NULL,
	 0,
	 NULL,
	 NULL,
	 0 );
	pff_test_image_add_folder(
	 image,
	 PFF_TEST_IMAGE_IDENTIFIER_INBOX_FOLDER,
	 PFF_TEST_IMAGE_IDENTIFIER_SUBTREE_FOLDER,
	 "Inbox",
	 "IPF.Note",
	 NULL,
	 NULL,
	 0,
	 message_identifiers,
	 message_subjects,
	 PFF_TEST_IMAGE_NUMBER_OF_MESSAGES,
	 associated_contents,
	 associated_content_names,
	 1 );
	pff_test_image_add_folder(
	 image,
	 PFF_TEST_IMAGE_IDENTIFIER_DELETED_FOLDER,
	 PFF_TEST_IMAGE_IDENTIFIER_SUBTREE_FOLDER,
	 "Deleted Items",
	 "IPF.Contact",
	 NULL,
	 NULL,
	 0,
	 NULL,
	 NULL,
	 0,
	 NULL,
	 NULL,
	 0 );
	pff_test_image_add_folder(
	 image,
	 PFF_TEST_IMAGE_IDENTIFIER_SEARCH_FOLDER,
	 PFF_TEST_IMAGE_IDENTIFIER_ROOT_FOLDER,
	 "Search Root",
	 NULL,
	 NULL,
	 NULL,
	 0,
	 NULL,
	 NULL,
	 0,
	 NULL,
	 NULL,
	 0 );

	pff_test_image_add_unknowns(
	 image,
	 PFF_TEST_IMAGE_IDENTIFIER_INBOX_FOLDER );

	/* Messages, the associated content and the orphan message
	 */
	for( message_index = 0;
	     message_index < ( PFF_TEST_IMAGE_NUMBER_OF_MESSAGES + 2 );
	     message_index++ )
	{
		number_of_properties = 0;

		if( message_index < PFF_TEST_IMAGE_NUMBER_OF_MESSAGES )
		{
			identifier = message_identifiers[ message_index ];

			pff_test_image_set_message_properties(
			 properties,
			 &number_of_properties,
			 message_classes[ message_index ],
			 ( message_index < 2 ) || ( ( message_index % 2 ) == 0 ) );
		}
		else
		{
			identifier = ( message_index == PFF_TEST_IMAGE_NUMBER_OF_MESSAGES )
			           ? PFF_TEST_IMAGE_IDENTIFIER_ASSOCIATED_CONTENT
			           : PFF_TEST_IMAGE_IDENTIFIER_ORPHAN_MESSAGE;

			pff_test_image_set_message_properties(
			 properties,
			 &number_of_properties,
			 "IPM.Note",
			 0 );
		}
		if( message_index == 0 )
		{
			pff_test_image_set_value_type_properties(
			 properties,
			 &number_of_properties );
		}
		else if( message_index == 1 )
		{
			/* Message with ASCII strings
			 */
			pff_test_image_set_property(
			 properties,
			 &number_of_properties,
			 0x001a,
			 PFF_TEST_IMAGE_ASCII,
			 0,
			 "IPM.Note",
			 0 );
			pff_test_image_set_property(
			 properties,
			 &number_of_properties,
			 0x0037,
			 PFF_TEST_IMAGE_ASCII,
			 0,
			 "plain",
			 0 );
			pff_test_image_set_property(
			 properties,
			 &number_of_properties,
			 0x007d,
			 PFF_TEST_IMAGE_ASCII,
			 0,
			 "Subject: plain\r\n\r\n",
			 0 );
			pff_test_image_set_property(
			 properties,
			 &number_of_properties,
			 0x1000,
			 PFF_TEST_IMAGE_ASCII,
			 0,
			 "ascii body",
			 0 );
			pff_test_image_set_property(
			 properties,
			 &number_of_properties,
			 0x3ffd,
			 PFF_TEST_IMAGE_INT32,
			 1252,
			 NULL,
			 0 );
		}
		data_identifier = pff_test_image_write_property_context(
		                   image,
		                   &heap,
		                   properties,
		                   number_of_properties );

		if( ( message_index == 0 )
		 || ( message_index >= 2 ) )
		{
			pff_test_image_heap_add_sub_node(
			 &heap,
			 0x0692,
			 pff_test_image_write_recipients(
			  image ),
			 0 );
		}
		if( ( message_index == 0 )
		 || ( message_index == ( PFF_TEST_IMAGE_NUMBER_OF_MESSAGES + 1 ) ) )
		{
			pff_test_image_add_attachments(
			 image,
			 &heap );
		}
		pff_test_image_add_descriptor(
		 image,
		 identifier,
		 data_identifier,
		 pff_test_image_write_local_descriptors(
		  image,
		  heap.sub_nodes,
		  heap.number_of_sub_nodes ),
		 ( message_index == ( PFF_TEST_IMAGE_NUMBER_OF_MESSAGES + 1 ) ) ? 0x09999022UL : PFF_TEST_IMAGE_IDENTIFIER_INBOX_FOLDER );
	}
}

/* Writes an index node page
 * Returns the offset of the page
 */
size_t pff_test_image_write_index_node(
        pff_test_image_t *image,
        const pff_test_image_index_entry_t *entries,
        int number_of_entries,
        uint8_t page_type,
        uint8_t level,
        uint32_t *back_pointer )
{
	uint8_t *entry_data = NULL;
	uint8_t *page_data  = NULL;
	size_t entry_size   = 0;
	size_t page_offset  = 0;
	size_t page_size    = 0;
	size_t word_size    = 0;
	int entry_index     = 0;
	int maximum         = 0;

	page_size = pff_test_image_get_page_size(
	             image );
	word_size = pff_test_image_get_word_size(
	             image );

	pff_test_image_align_offset(
	 image,
	 page_size );

	page_offset = image->offset;

	if( ( page_offset + page_size ) > PFF_TEST_IMAGE_MAXIMUM_SIZE )
	{
		return( 0 );
	}
	page_data = &( image->data[ page_offset ] );

	*back_pointer           = image->next_identifier;
	image->next_identifier += 4;

	if( ( level == 0 )
	 && ( page_type == 0x81 ) )
	{
		entry_size = ( word_size == 4 ) ? 16 : 32;
	}
	else if( ( level == 0 )
	      && ( word_size == 8 ) )
	{
		entry_size = 24;
	}
	else
	{
		entry_size = 3 * word_size;
	}
	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		entry_data = &( page_data[ (size_t) entry_index * entry_size ] );

		pff_test_image_set_value(
		 entry_data,
		 entries[ entry_index ].identifier,
		 word_size );
		pff_test_image_set_value(
		 &( entry_data[ word_size ] ),
		 entries[ entry_index ].value,
		 word_size );

		if( level != 0 )
		{
			/* Branch node entry: identifier, back pointer and offset
			 */
			pff_test_image_set_value(
			 &( entry_data[ 2 * word_size ] ),
			 entries[ entry_index ].sub_value,
			 word_size );
		}
		else if( page_type == 0x81 )
		{
			pff_test_image_set_value(
			 &( entry_data[ 2 * word_size ] ),
			 entries[ entry_index ].sub_value,
			 word_size );
			pff_test_image_set_value(
			 &( entry_data[ 3 * word_size ] ),
			 entries[ entry_index ].parent_identifier,
			 4 );
		}
		else
		{
			/* Data size and reference count
			 */
			pff_test_image_set_value(
			 &( entry_data[ 2 * word_size ] ),
			 entries[ entry_index ].sub_value,
			 2 );
			pff_test_image_set_value(
			 &( entry_data[ ( 2 * word_size ) + 2 ] ),
			 2,
			 2 );
		}
	}
	if( image->type == PFF_TEST_IMAGE_TYPE_32BIT )
	{
		maximum = (int) ( 496 / entry_size );

		page_data[ 496 ] = (uint8_t) number_of_entries;
		page_data[ 497 ] = (uint8_t) maximum;
		page_data[ 498 ] = (uint8_t) entry_size;
		page_data[ 499 ] = level;
		page_data[ 500 ] = page_type;
		page_data[ 501 ] = page_type;

		pff_test_image_set_value(
		 &( page_data[ 504 ] ),
		 *back_pointer,
		 4 );
		pff_test_image_set_value(
		 &( page_data[ 508 ] ),
		 pff_test_image_checksum(
		  page_data,
		  500 ),
		 4 );
	}
	else if( image->type == PFF_TEST_IMAGE_TYPE_64BIT )
	{
		maximum = (int) ( 488 / entry_size );

		page_data[ 488 ] = (uint8_t) number_of_entries;
		page_data[ 489 ] = (uint8_t) maximum;
		page_data[ 490 ] = (uint8_t) entry_size;
		page_data[ 491 ] = level;
		page_data[ 496 ] = page_type;
		page_data[ 497 ] = page_type;

		pff_test_image_set_value(
		 &( page_data[ 500 ] ),
		 pff_test_image_checksum(
		  page_data,
		  496 ),
		 4 );
		pff_test_image_set_value(
		 &( page_data[ 504 ] ),
		 *back_pointer,
		 8 );
	}
	else
	{
		maximum = (int) ( 4056 / entry_size );

		pff_test_image_set_value(
		 &( page_data[ 4056 ] ),
		 number_of_entries,
		 2 );
		pff_test_image_set_value(
		 &( page_data[ 4058 ] ),
		 maximum,
		 2 );

		page_data[ 4060 ] = (uint8_t) entry_size;
		page_data[ 4061 ] = level;
		page_data[ 4072 ] = page_type;
		page_data[ 4073 ] = page_type;

		pff_test_image_set_value(
		 &( page_data[ 4080 ] ),
		 *back_pointer,
		 8 );
		pff_test_image_set_value(
		 &( page_data[ 4076 ] ),
		 pff_test_image_checksum(
		  page_data,
		  4072 ),
		 4 );
	}
	image->offset += page_size;

	return( page_offset );
}

/* Writes an index B-tree
 * Returns the offset of the root node
 */
size_t pff_test_image_write_index(
        pff_test_image_t *image,
        const pff_test_image_index_entry_t *entries,
        int number_of_entries,
        uint8_t page_type,
        uint32_t *back_pointer )
{
	pff_test_image_index_entry_t branch_entries[ 2 ][ 32 ];

	const pff_test_image_index_entry_t *node_entries = NULL;
	size_t page_offset                               = 0;
	uint32_t node_back_pointer                       = 0;
	uint8_t level                                    = 0;
	int entry_index                                  = 0;
	int entries_per_node                             = 8;
	int number_of_node_entries                       = 0;
	int number_of_nodes                              = 0;

	node_entries = entries;

	while( level < 4 )
	{
		number_of_nodes = 0;

		for( entry_index = 0;
		     ( entry_index < number_of_entries ) && ( number_of_nodes < 32 );
		     entry_index += entries_per_node )
		{
			number_of_node_entries = number_of_entries - entry_index;

			if( number_of_node_entries > entries_per_node )
			{
				number_of_node_entries = entries_per_node;
			}
			page_offset = pff_test_image_write_index_node(
			               image,
			               &( node_entries[ entry_index ] ),
			               number_of_node_entries,
			               page_type,
			               level,
			               &node_back_pointer );

			branch_entries[ level % 2 ][ number_of_nodes ].identifier = node_entries[ entry_index ].identifier;
			branch_entries[ level % 2 ][ number_of_nodes ].value      = node_back_pointer;
			branch_entries[ level % 2 ][ number_of_nodes ].sub_value  = (uint32_t) page_offset;

			number_of_nodes++;
		}
		if( number_of_nodes <= 1 )
		{
			break;
		}
		node_entries      = branch_entries[ level % 2 ];
		number_of_entries = number_of_nodes;
		level++;
	}
	*back_pointer = node_back_pointer;

	return( page_offset );
}

/* Writes an allocation table with a single unallocated range
 */
void pff_test_image_write_allocation_table(
      pff_test_image_t *image,
      size_t table_offset,
      size_t unit_size,
      uint8_t table_type,
      size_t unallocated_start_offset,
      size_t unallocated_end_offset )
{
	uint8_t *bitmap_data = NULL;
	uint8_t *table_data  = NULL;
	size_t base_offset   = 0x4400;
	size_t bitmap_size   = 496;
	size_t bit_index     = 0;

	table_data  = &( image->data[ table_offset ] );
	bitmap_data = table_data;

	if( image->type == PFF_TEST_IMAGE_TYPE_32BIT )
	{
		bitmap_data = &( table_data[ 4 ] );
	}
	else if( image->type == PFF_TEST_IMAGE_TYPE_64BIT_4K_PAGE )
	{
		base_offset = 0x22000;
		bitmap_size = 4072;
	}
	memory_set(
	 bitmap_data,
	 0xff,
	 bitmap_size );

	for( bit_index = ( unallocated_start_offset - base_offset ) / unit_size;
	     bit_index < ( ( unallocated_end_offset - base_offset ) / unit_size );
	     bit_index++ )
	{
		bitmap_data[ bit_index / 8 ] &= (uint8_t) ~( 0x80 >> ( bit_index % 8 ) );
	}
	if( image->type == PFF_TEST_IMAGE_TYPE_32BIT )
	{
		table_data[ 500 ] = table_type;
		table_data[ 501 ] = table_type;

		pff_test_image_set_value(
		 &( table_data[ 504 ] ),
		 table_offset,
		 4 );
		pff_test_image_set_value(
		 &( table_data[ 508 ] ),
		 pff_test_image_checksum(
		  bitmap_data,
		  bitmap_size ),
		 4 );
	}
	else if( image->type == PFF_TEST_IMAGE_TYPE_64BIT )
	{
		table_data[ 496 ] = table_type;
		table_data[ 497 ] = table_type;

		pff_test_image_set_value(
		 &( table_data[ 500 ] ),
		 pff_test_image_checksum(
		  bitmap_data,
		  bitmap_size ),
		 4 );
		pff_test_image_set_value(
		 &( table_data[ 504 ] ),
		 table_offset,
		 8 );
	}
	else
	{
		table_data[ 4072 ] = table_type;
		table_data[ 4073 ] = table_type;

		pff_test_image_set_value(
		 &( table_data[ 4076 ] ),
		 pff_test_image_checksum(
		  bitmap_data,
		  bitmap_size ),
		 4 );
		pff_test_image_set_value(
		 &( table_data[ 4080 ] ),
		 table_offset,
		 8 );
	}
}

/* Writes the items that have been deleted but are still present in unallocated space
 */
void pff_test_image_write_deleted_items(
      pff_test_image_t *image,
      size_t *unallocated_data_range,
      size_t *unallocated_page_range )
{
	pff_test_image_index_entry_t deleted_descriptors[ 5 ];
	pff_test_image_index_entry_t deleted_blocks[ 4 ];
	pff_test_image_property_t properties[ 3 ];
	uint8_t body[ 600 ];

	pff_test_image_heap_t heap;

	uint32_t back_pointer        = 0;
	uint32_t data_identifier_a   = 0;
	uint32_t data_identifier_b   = 0;
	uint32_t local_identifier_b  = 0;
	int entry_index              = 0;
	int first_entry_index        = 0;
	int number_of_deleted_blocks = 0;
	int number_of_properties     = 0;

	memory_set(
	 body,
	 'y',
	 600 );

	pff_test_image_align_offset(
	 image,
	 4096 );

	unallocated_data_range[ 0 ] = image->offset;

	/* A deleted message with data blocks that only a deleted index node refers to
	 */
	first_entry_index = image->number_of_offsets_index_entries;

	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x001a,
	 PFF_TEST_IMAGE_UNICODE,
	 0,
	 "IPM.Note",
	 0 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x0037,
	 PFF_TEST_IMAGE_UNICODE,
	 0,
	 "Deleted A",
	 0 );

	data_identifier_a = pff_test_image_write_property_context(
	                     image,
	                     &heap,
	                     properties,
	                     number_of_properties );

	while( ( image->number_of_offsets_index_entries > first_entry_index )
	    && ( number_of_deleted_blocks < 4 ) )
	{
		image->number_of_offsets_index_entries--;

		deleted_blocks[ number_of_deleted_blocks++ ] = image->offsets_index[ image->number_of_offsets_index_entries ];
	}
	/* A deleted message with data blocks that still are in the offsets index
	 */
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x0037,
	 PFF_TEST_IMAGE_UNICODE,
	 0,
	 "Deleted B",
	 0 );
	pff_test_image_set_property(
	 properties,
	 &number_of_properties,
	 0x1000,
	 PFF_TEST_IMAGE_BINARY,
	 0,
	 body,
	 600 );

	data_identifier_b  = pff_test_image_write_property_context(
	                      image,
	                      &heap,
	                      properties,
	                      number_of_properties );
	local_identifier_b = pff_test_image_write_local_descriptors(
	                      image,
	                      heap.sub_nodes,
	                      heap.number_of_sub_nodes );

	/* A data block that no index refers to
	 */
	pff_test_image_write_block(
	 image,
	 body,
	 100,
	 0 );

	image->number_of_offsets_index_entries--;

	pff_test_image_align_offset(
	 image,
	 4096 );

	unallocated_data_range[ 1 ] = image->offset;
	unallocated_page_range[ 0 ] = image->offset;

	pff_test_image_write_index_node(
	 image,
	 deleted_blocks,
	 number_of_deleted_blocks,
	 0x80,
	 0,
	 &back_pointer );

	memory_set(
	 deleted_descriptors,
	 0,
	 sizeof( deleted_descriptors ) );

	deleted_descriptors[ 0 ].identifier = PFF_TEST_IMAGE_IDENTIFIER_DELETED_MESSAGE;
	deleted_descriptors[ 0 ].value      = data_identifier_a;
	deleted_descriptors[ 1 ].identifier = 0x00201024UL;
	deleted_descriptors[ 1 ].value      = data_identifier_b;
	deleted_descriptors[ 1 ].sub_value  = local_identifier_b;
	/* The data and local descriptors of these do not exist
	 */
	deleted_descriptors[ 2 ].identifier = 0x00201044UL;
	deleted_descriptors[ 2 ].value      = 0x0007f000UL;
	deleted_descriptors[ 3 ].identifier = 0x00201064UL;
	deleted_descriptors[ 3 ].value      = data_identifier_b;
	deleted_descriptors[ 3 ].sub_value  = 0x0007f002UL;
	/* An identifier that is still in use
	 */
	deleted_descriptors[ 4 ].identifier = PFF_TEST_IMAGE_IDENTIFIER_INBOX_FOLDER;
	deleted_descriptors[ 4 ].value      = data_identifier_b;

	for( entry_index = 0;
	     entry_index < 5;
	     entry_index++ )
	{
		deleted_descriptors[ entry_index ].parent_identifier = PFF_TEST_IMAGE_IDENTIFIER_INBOX_FOLDER;
	}
	deleted_descriptors[ 3 ].parent_identifier = 0x09999022UL;

	pff_test_image_write_index_node(
	 image,
	 deleted_descriptors,
	 5,
	 0x81,
	 0,
	 &back_pointer );

	pff_test_image_align_offset(
	 image,
	 4096 );

	unallocated_page_range[ 1 ] = image->offset;
}

/* Creates an image
 * Returns 1 if successful or 0 if not
 */
int pff_test_image_initialize(
     pff_test_image_t **image,
     int type,
     uint8_t flags )
{
	size_t unallocated_data_range[ 2 ]  = { 0, 0 };
	size_t unallocated_page_range[ 2 ]  = { 0, 0 };
	pff_test_image_t *safe_image        = NULL;
	uint8_t *header_data                = NULL;
	size_t end_offset                   = 0;
	uint32_t descriptors_back_pointer   = 0;
	uint32_t offsets_back_pointer       = 0;

	if( ( image == NULL )
	 || ( *image != NULL ) )
	{
		return( 0 );
	}
	safe_image = memory_allocate_structure(
	              pff_test_image_t );

	if( safe_image == NULL )
	{
		return( 0 );
	}
	memory_set(
	 safe_image,
	 0,
	 sizeof( pff_test_image_t ) );

	safe_image->type            = type;
	safe_image->flags           = flags;
	safe_image->next_identifier = 4;
	safe_image->offset          = 0x4800;

	if( type == PFF_TEST_IMAGE_TYPE_64BIT_4K_PAGE )
	{
		safe_image->offset = 0x23000;
	}
	pff_test_image_write_items(
	 safe_image );

	if( ( flags & PFF_TEST_IMAGE_FLAG_DELETED_ITEMS ) != 0 )
	{
		pff_test_image_write_deleted_items(
		 safe_image,
		 unallocated_data_range,
		 unallocated_page_range );
	}
	safe_image->descriptors_index_offset = pff_test_image_write_index(
	                                        safe_image,
	                                        safe_image->descriptors_index,
	                                        safe_image->number_of_descriptors_index_entries,
	                                        0x81,
	                                        &descriptors_back_pointer );

	safe_image->offsets_index_offset = pff_test_image_write_index(
	                                    safe_image,
	                                    safe_image->offsets_index,
	                                    safe_image->number_of_offsets_index_entries,
	                                    0x80,
	                                    &offsets_back_pointer );

	pff_test_image_align_offset(
	 safe_image,
	 pff_test_image_get_page_size(
	  safe_image ) );

	end_offset            = safe_image->offset;
	safe_image->data_size = end_offset;

	safe_image->unallocated_data_offset = unallocated_data_range[ 0 ];

	if( unallocated_data_range[ 0 ] == 0 )
	{
		unallocated_data_range[ 0 ] = 0x23000;
		unallocated_data_range[ 1 ] = 0x23000;
		unallocated_page_range[ 0 ] = 0x23000;
		unallocated_page_range[ 1 ] = 0x23000;
	}
	if( type == PFF_TEST_IMAGE_TYPE_64BIT_4K_PAGE )
	{
		/* The 4k page format has no page allocation table
		 */
		pff_test_image_write_allocation_table(
		 safe_image,
		 0x22000,
		 512,
		 0x84,
		 unallocated_data_range[ 0 ],
		 unallocated_page_range[ 1 ] );
	}
	else
	{
		pff_test_image_write_allocation_table(
		 safe_image,
		 0x4400,
		 64,
		 0x84,
		 unallocated_data_range[ 0 ],
		 unallocated_data_range[ 1 ] );
		pff_test_image_write_allocation_table(
		 safe_image,
		 0x4600,
		 512,
		 0x83,
		 unallocated_page_range[ 0 ],
		 unallocated_page_range[ 1 ] );
	}
	header_data = safe_image->data;

	memory_copy(
	 header_data,
	 "!BDN",
	 4 );
	memory_copy(
	 &( header_data[ 8 ] ),
	 "SM",
	 2 );

	pff_test_image_set_value(
	 &( header_data[ 12 ] ),
	 19,
	 2 );

	header_data[ 14 ] = 0x01;
	header_data[ 15 ] = 0x01;

	if( type == PFF_TEST_IMAGE_TYPE_32BIT )
	{
		pff_test_image_set_value(
		 &( header_data[ 10 ] ),
		 14,
		 2 );
		pff_test_image_set_value(
		 &( header_data[ 168 ] ),
		 end_offset,
		 4 );
		pff_test_image_set_value(
		 &( header_data[ 184 ] ),
		 descriptors_back_pointer,
		 4 );
		pff_test_image_set_value(
		 &( header_data[ 188 ] ),
		 safe_image->descriptors_index_offset,
		 4 );
		pff_test_image_set_value(
		 &( header_data[ 192 ] ),
		 offsets_back_pointer,
		 4 );
		pff_test_image_set_value(
		 &( header_data[ 196 ] ),
		 safe_image->offsets_index_offset,
		 4 );

		header_data[ 200 ] = 2;
		header_data[ 460 ] = 0x80;
		header_data[ 461 ] = ( flags & PFF_TEST_IMAGE_FLAG_COMPRESSIBLE_ENCRYPTION ) != 0 ? 1 : 0;
	}
	else
	{
		pff_test_image_set_value(
		 &( header_data[ 10 ] ),
		 ( type == PFF_TEST_IMAGE_TYPE_64BIT ) ? 23 : 36,
		 2 );
		pff_test_image_set_value(
		 &( header_data[ 184 ] ),
		 end_offset,
		 8 );
		pff_test_image_set_value(
		 &( header_data[ 216 ] ),
		 descriptors_back_pointer,
		 8 );
		pff_test_image_set_value(
		 &( header_data[ 224 ] ),
		 safe_image->descriptors_index_offset,
		 8 );
		pff_test_image_set_value(
		 &( header_data[ 232 ] ),
		 offsets_back_pointer,
		 8 );
		pff_test_image_set_value(
		 &( header_data[ 240 ] ),
		 safe_image->offsets_index_offset,
		 8 );

		header_data[ 248 ] = 2;
		header_data[ 512 ] = 0x80;
		header_data[ 513 ] = ( flags & PFF_TEST_IMAGE_FLAG_COMPRESSIBLE_ENCRYPTION ) != 0 ? 1 : 0;

		pff_test_image_set_value(
		 &( header_data[ 524 ] ),
		 pff_test_image_checksum(
		  &( header_data[ 8 ] ),
		  516 ),
		 4 );
	}
	pff_test_image_set_value(
	 &( header_data[ 4 ] ),
	 pff_test_image_checksum(
	  &( header_data[ 8 ] ),
	  471 ),
	 4 );

	*image = safe_image;

	return( 1 );
}

void pff_test_image_free(
      pff_test_image_t **image )
{
	if( ( image != NULL )
	 && ( *image != NULL ) )
	{
		memory_free(
		 *image );

		*image = NULL;
	}
}

const pff_test_image_index_entry_t *pff_test_image_get_descriptor(
                                     pff_test_image_t *image,
                                     uint32_t identifier )
{
	int entry_index = 0;

	for( entry_index = 0;
	     entry_index < image->number_of_descriptors_index_entries;
	     entry_index++ )
	{
		if( image->descriptors_index[ entry_index ].identifier == identifier )
		{
			return( &( image->descriptors_index[ entry_index ] ) );
		}
	}
	return( NULL );
}

const pff_test_image_index_entry_t *pff_test_image_get_block(
                                     pff_test_image_t *image,
                                     uint32_t identifier )
{
	int entry_index = 0;

	for( entry_index = 0;
	     entry_index < image->number_of_offsets_index_entries;
	     entry_index++ )
	{
		if( image->offsets_index[ entry_index ].identifier == identifier )
		{
			return( &( image->offsets_index[ entry_index ] ) );
		}
	}
	return( NULL );
}

/* Writes the image to a file
 * Returns 1 if successful or 0 if not
 */
int pff_test_image_write_file(
     pff_test_image_t *image,
     const system_character_t *filename )
{
	FILE *file_stream = NULL;
	int result        = 1;

#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	file_stream = file_stream_open_wide(
	               filename,
	               _SYSTEM_STRING( FILE_STREAM_BINARY_OPEN_WRITE ) );
#else
	file_stream = file_stream_open(
	               filename,
	               FILE_STREAM_BINARY_OPEN_WRITE );
#endif

	if( file_stream == NULL )
	{
		return( 0 );
	}
	if( file_stream_write(
	     file_stream,
	     image->data,
	     image->data_size ) != image->data_size )
	{
		result = 0;
	}
	if( file_stream_close(
	     file_stream ) != 0 )
	{
		result = 0;
	}
	return( result );
}
