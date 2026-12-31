/*
 * Checksum functions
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

#include <common.h>
#include <byte_stream.h>
#include <types.h>

#include "libpff_libcerror.h"

/* Tables of CRC-32 values of 8-bit values
 * Table n contains the CRC-32 values of an 8-bit value followed by n zero bytes
 */
uint32_t libpff_checksum_crc32_table[ 8 ][ 256 ];

/* Value to indicate the CRC-32 table been computed
 */
int libpff_checksum_crc32_table_computed = 0;

/* Initializes the internal CRC-32 tables
 * The tables speed up the CRC-32 calculation
 */
void libpff_checksum_initialize_crc32_table(
      uint32_t polynomial )
{
	uint32_t checksum    = 0;
	uint32_t table_index = 0;
	uint8_t bit_iterator = 0;
	uint8_t table_number = 0;

	for( table_index = 0;
	     table_index < 256;
	     table_index++ )
	{
		checksum = (uint32_t) table_index;

		for( bit_iterator = 0;
		     bit_iterator < 8;
		     bit_iterator++ )
		{
			if( checksum & 1 )
			{
				checksum = polynomial ^ ( checksum >> 1 );
			}
			else
			{
				checksum = checksum >> 1;
			}
		}
		libpff_checksum_crc32_table[ 0 ][ table_index ] = checksum;
	}
	for( table_number = 1;
	     table_number < 8;
	     table_number++ )
	{
		for( table_index = 0;
		     table_index < 256;
		     table_index++ )
		{
			checksum = libpff_checksum_crc32_table[ table_number - 1 ][ table_index ];

			libpff_checksum_crc32_table[ table_number ][ table_index ] = libpff_checksum_crc32_table[ 0 ][ checksum & 0x000000ffUL ] ^ ( checksum >> 8 );
		}
	}
	libpff_checksum_crc32_table_computed = 1;
}

/* Calculates the CRC-32 checksum of a buffer
 * Returns 1 if successful or -1 on error
 */
int libpff_checksum_calculate_crc32(
     uint32_t *checksum,
     const uint8_t *buffer,
     size_t size,
     uint32_t initial_value,
     libcerror_error_t **error )
{
	static char *function  = "libpff_checksum_calculate_crc32";
	size_t buffer_offset   = 0;
	uint32_t safe_checksum = 0;
	uint32_t table_index   = 0;

	if( checksum == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid checksum.",
		 function );

		return( -1 );
	}
	if( buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid buffer.",
		 function );

		return( -1 );
	}
	if( size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid size value exceeds maximum.",
		 function );

		return( -1 );
	}
        if( libpff_checksum_crc32_table_computed == 0 )
	{
		libpff_checksum_initialize_crc32_table(
		 0xedb88320UL );
	}
	safe_checksum = initial_value ^ (uint32_t) 0xffffffffUL;

        for( buffer_offset = 0;
	     buffer_offset < size;
	     buffer_offset++ )
	{
		table_index = ( safe_checksum ^ buffer[ buffer_offset ] ) & 0x000000ffUL;

		safe_checksum = libpff_checksum_crc32_table[ 0 ][ table_index ] ^ ( safe_checksum >> 8 );
        }
        *checksum = safe_checksum ^ 0xffffffffUL;

	return( 1 );
}

/* Calculates the weak CRC-32 checksum of a buffer
 * Returns 1 if successful or -1 on error
 */
int libpff_checksum_calculate_weak_crc32(
     uint32_t *checksum,
     const uint8_t *buffer,
     size_t size,
     uint32_t initial_value,
     libcerror_error_t **error )
{
	static char *function  = "libpff_checksum_calculate_weak_crc32";
	size_t buffer_offset   = 0;
	uint32_t safe_checksum = 0;
	uint32_t table_index   = 0;
	uint32_t value_32bit   = 0;

	if( checksum == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid checksum.",
		 function );

		return( -1 );
	}
	if( buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid buffer.",
		 function );

		return( -1 );
	}
	if( size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid size value exceeds maximum.",
		 function );

		return( -1 );
	}
        if( libpff_checksum_crc32_table_computed == 0 )
	{
		libpff_checksum_initialize_crc32_table(
		 0xedb88320UL );
	}
	safe_checksum = initial_value;

	while( ( size - buffer_offset ) >= 8 )
	{
		byte_stream_copy_to_uint32_little_endian(
		 &( buffer[ buffer_offset ] ),
		 value_32bit );

		safe_checksum ^= value_32bit;

		byte_stream_copy_to_uint32_little_endian(
		 &( buffer[ buffer_offset + 4 ] ),
		 value_32bit );

		safe_checksum = libpff_checksum_crc32_table[ 7 ][ safe_checksum & 0x000000ffUL ]
		              ^ libpff_checksum_crc32_table[ 6 ][ ( safe_checksum >> 8 ) & 0x000000ffUL ]
		              ^ libpff_checksum_crc32_table[ 5 ][ ( safe_checksum >> 16 ) & 0x000000ffUL ]
		              ^ libpff_checksum_crc32_table[ 4 ][ safe_checksum >> 24 ]
		              ^ libpff_checksum_crc32_table[ 3 ][ value_32bit & 0x000000ffUL ]
		              ^ libpff_checksum_crc32_table[ 2 ][ ( value_32bit >> 8 ) & 0x000000ffUL ]
		              ^ libpff_checksum_crc32_table[ 1 ][ ( value_32bit >> 16 ) & 0x000000ffUL ]
		              ^ libpff_checksum_crc32_table[ 0 ][ value_32bit >> 24 ];

		buffer_offset += 8;
	}
	while( buffer_offset < size )
	{
		table_index = ( safe_checksum ^ buffer[ buffer_offset ] ) & 0x000000ffUL;

		safe_checksum = libpff_checksum_crc32_table[ 0 ][ table_index ] ^ ( safe_checksum >> 8 );

		buffer_offset++;
	}
	*checksum = safe_checksum;

        return( 1 );
}

