/*
 * Library tests using a synthetic file image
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
#include <file_stream.h>
#include <memory.h>
#include <narrow_string.h>
#include <system_string.h>
#include <types.h>
#include <wide_string.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "pff_test_functions.h"
#include "pff_test_image.h"
#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"

/* The deprecated functions are tested as well
 */
#if defined( __GNUC__ )
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif

#if !defined( LIBPFF_HAVE_BFIO )

LIBPFF_EXTERN \
int libpff_file_open_file_io_handle(
     libpff_file_t *file,
     libbfio_handle_t *file_io_handle,
     int access_flags,
     libpff_error_t **error );

LIBPFF_EXTERN \
int libpff_attachment_get_data_file_io_handle(
     libpff_item_t *attachment,
     libbfio_handle_t **file_io_handle,
     libpff_error_t **error );

#endif /* !defined( LIBPFF_HAVE_BFIO ) */

/* An IO handle that reads from memory and fails after a number of reads
 */
typedef struct pff_test_io_handle pff_test_io_handle_t;

struct pff_test_io_handle
{
	const uint8_t *data;
	size_t data_size;
	off64_t offset;
	int is_open;
};

/* The number of reads that succeed before a read fails, -1 represents never fail
 */
static int pff_test_synthetic_file_reads_before_fail = -1;

int pff_test_synthetic_file_io_free(
     intptr_t **io_handle,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	memory_free(
	 *io_handle );

	*io_handle = NULL;

	return( 1 );
}

int pff_test_synthetic_file_io_open(
     intptr_t *io_handle,
     int access_flags PFF_TEST_ATTRIBUTE_UNUSED,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( access_flags )
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	( (pff_test_io_handle_t *) io_handle )->is_open = 1;

	return( 1 );
}

int pff_test_synthetic_file_io_close(
     intptr_t *io_handle,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	( (pff_test_io_handle_t *) io_handle )->is_open = 0;

	return( 0 );
}

ssize_t pff_test_synthetic_file_io_read(
         intptr_t *io_handle,
         uint8_t *buffer,
         size_t size,
         libcerror_error_t **error )
{
	pff_test_io_handle_t *test_io_handle = (pff_test_io_handle_t *) io_handle;
	size_t buffer_index                  = 0;

	if( pff_test_synthetic_file_reads_before_fail == 0 )
	{
		pff_test_synthetic_file_reads_before_fail = -1;

		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_READ_FAILED,
		 "pff_test_synthetic_file_io_read: read failed." );

		return( -1 );
	}
	else if( pff_test_synthetic_file_reads_before_fail > 0 )
	{
		pff_test_synthetic_file_reads_before_fail--;
	}
	if( test_io_handle->offset >= (off64_t) test_io_handle->data_size )
	{
		return( 0 );
	}
	if( size > ( test_io_handle->data_size - (size_t) test_io_handle->offset ) )
	{
		size = test_io_handle->data_size - (size_t) test_io_handle->offset;
	}
	/* memory_copy() is not used since it can be set to fail
	 */
	for( buffer_index = 0;
	     buffer_index < size;
	     buffer_index++ )
	{
		buffer[ buffer_index ] = test_io_handle->data[ test_io_handle->offset++ ];
	}

	return( (ssize_t) size );
}

off64_t pff_test_synthetic_file_io_seek_offset(
         intptr_t *io_handle,
         off64_t offset,
         int whence,
         libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	pff_test_io_handle_t *test_io_handle = (pff_test_io_handle_t *) io_handle;

	PFF_TEST_UNREFERENCED_PARAMETER( error )

	if( whence == SEEK_CUR )
	{
		offset += test_io_handle->offset;
	}
	else if( whence == SEEK_END )
	{
		offset += (off64_t) test_io_handle->data_size;
	}
	test_io_handle->offset = offset;

	return( offset );
}

int pff_test_synthetic_file_io_exists(
     intptr_t *io_handle PFF_TEST_ATTRIBUTE_UNUSED,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( io_handle )
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	return( 1 );
}

int pff_test_synthetic_file_io_is_open(
     intptr_t *io_handle,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	return( ( (pff_test_io_handle_t *) io_handle )->is_open );
}

int pff_test_synthetic_file_io_get_size(
     intptr_t *io_handle,
     size64_t *size,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	*size = (size64_t) ( (pff_test_io_handle_t *) io_handle )->data_size;

	return( 1 );
}

/* Opens a file on the image data
 * Returns 1 if successful or -1 on error
 */
int pff_test_synthetic_file_open(
     libpff_file_t **file,
     libbfio_handle_t **file_io_handle,
     const uint8_t *data,
     size_t data_size,
     libcerror_error_t **error )
{
	pff_test_io_handle_t *io_handle = NULL;

	io_handle = memory_allocate_structure(
	             pff_test_io_handle_t );

	if( io_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "pff_test_synthetic_file_open: unable to create IO handle." );

		return( -1 );
	}
	io_handle->data      = data;
	io_handle->data_size = data_size;
	io_handle->offset    = 0;
	io_handle->is_open   = 0;

	if( libbfio_handle_initialize(
	     file_io_handle,
	     (intptr_t *) io_handle,
	     pff_test_synthetic_file_io_free,
	     NULL,
	     pff_test_synthetic_file_io_open,
	     pff_test_synthetic_file_io_close,
	     pff_test_synthetic_file_io_read,
	     NULL,
	     pff_test_synthetic_file_io_seek_offset,
	     pff_test_synthetic_file_io_exists,
	     pff_test_synthetic_file_io_is_open,
	     pff_test_synthetic_file_io_get_size,
	     LIBBFIO_FLAG_IO_HANDLE_MANAGED,
	     error ) != 1 )
	{
		memory_free(
		 io_handle );

		return( -1 );
	}
	if( libpff_file_initialize(
	     file,
	     error ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_open_file_io_handle(
	     *file,
	     *file_io_handle,
	     LIBPFF_OPEN_READ,
	     error ) != 1 )
	{
		goto on_error;
	}
	return( 1 );

on_error:
	if( *file != NULL )
	{
		libpff_file_free(
		 file,
		 NULL );
	}
	libbfio_handle_free(
	 file_io_handle,
	 NULL );

	return( -1 );
}

void pff_test_synthetic_file_close(
      libpff_file_t **file,
      libbfio_handle_t **file_io_handle )
{
	if( *file != NULL )
	{
		libpff_file_close(
		 *file,
		 NULL );
		libpff_file_free(
		 file,
		 NULL );
	}
	if( *file_io_handle != NULL )
	{
		libbfio_handle_free(
		 file_io_handle,
		 NULL );
	}
}

/* Retrieves a message from the inbox folder
 * Returns 1 if successful or -1 on error
 */
int pff_test_synthetic_file_get_message(
     libpff_file_t *file,
     int message_index,
     libpff_item_t **message,
     libcerror_error_t **error )
{
	return( libpff_file_get_item_by_identifier(
	         file,
	         PFF_TEST_IMAGE_IDENTIFIER_FIRST_MESSAGE + ( (uint32_t) message_index * 0x20 ),
	         message,
	         error ) );
}

/* A file with a retrieved target item and the output values of the functions
 */
typedef struct pff_test_synthetic_file_context pff_test_synthetic_file_context_t;

struct pff_test_synthetic_file_context
{
	libbfio_handle_t *file_io_handle;
	libbfio_handle_t *data_file_io_handle;
	libpff_file_t *file;
	libpff_item_t *item;
	libpff_item_t *parent_item;
	libpff_item_t *sub_item;
	libpff_record_set_t *record_set;
	libpff_record_entry_t *record_entry;
	libpff_multi_value_t *multi_value;
	libpff_name_to_id_map_entry_t *name_to_id_map_entry;
	uint8_t data[ 128 ];
	uint16_t utf16_data[ 64 ];
	uint8_t *value_data;
	double value_double;
	off64_t offset;
	size64_t size64;
	size_t size;
	uint64_t value_64bit;
	uint32_t value_32bit;
	uint32_t value_32bit2;
	uint16_t value_16bit;
	uint8_t value_8bit;
	int value_int;
};

/* Tests the file accessors of the different file format types
 * Returns 1 if successful or 0 if not
 */
int pff_test_synthetic_file_open_variants(
     void )
{
	int types[ 3 ]         = { PFF_TEST_IMAGE_TYPE_32BIT, PFF_TEST_IMAGE_TYPE_64BIT, PFF_TEST_IMAGE_TYPE_64BIT_4K_PAGE };
	uint8_t file_types[ 3 ] = { LIBPFF_FILE_TYPE_32BIT, LIBPFF_FILE_TYPE_64BIT, LIBPFF_FILE_TYPE_64BIT_4K_PAGE };

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_item_t *item              = NULL;
	libpff_item_t *message           = NULL;
	pff_test_image_t *image          = NULL;
	uint8_t body[ 32 ];
	size64_t file_size               = 0;
	size_t body_size                 = 0;
	uint8_t content_type             = 0;
	uint8_t encryption_type          = 0;
	uint8_t file_type                = 0;
	int number_of_items              = 0;
	int result                       = 0;
	int type_index                   = 0;
	uint8_t flags                    = 0;

	for( type_index = 0;
	     type_index < 7;
	     type_index++ )
	{
		flags = ( type_index < 3 ) ? PFF_TEST_IMAGE_FLAG_RECORD_ENTRIES_TREE : PFF_TEST_IMAGE_FLAG_COMPRESSIBLE_ENCRYPTION;

		/* The last variant has compressed blocks
		 */
		if( type_index == 6 )
		{
			flags = PFF_TEST_IMAGE_FLAG_COMPRESSED_BLOCKS;
		}

		result = pff_test_image_initialize(
		          &image,
		          types[ ( type_index == 6 ) ? 2 : ( type_index % 3 ) ],
		          flags );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_synthetic_file_open(
		          &file,
		          &file_io_handle,
		          image->data,
		          image->data_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_file_get_size(
		          file,
		          &file_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "file_size",
		 (uint64_t) file_size,
		 (uint64_t) image->data_size );

		result = libpff_file_get_content_type(
		          file,
		          &content_type,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "content_type",
		 content_type,
		 LIBPFF_FILE_CONTENT_TYPE_PST );

		result = libpff_file_get_type(
		          file,
		          &file_type,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "file_type",
		 file_type,
		 file_types[ ( type_index == 6 ) ? 2 : ( type_index % 3 ) ] );

		result = libpff_file_get_encryption_type(
		          file,
		          &encryption_type,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "encryption_type",
		 encryption_type,
		 ( flags == PFF_TEST_IMAGE_FLAG_COMPRESSIBLE_ENCRYPTION ) ? LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE : LIBPFF_ENCRYPTION_TYPE_NONE );

		result = libpff_file_get_number_of_orphan_items(
		          file,
		          &number_of_items,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_orphan_items",
		 number_of_items,
		 1 );

		result = libpff_file_get_orphan_item_by_index(
		          file,
		          0,
		          &item,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_item_free(
		          &item,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_synthetic_file_get_message(
		          file,
		          0,
		          &message,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_message_get_plain_text_body_size(
		          message,
		          &body_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "body_size",
		 body_size,
		 (size_t) 13 );

		result = libpff_message_get_plain_text_body(
		          message,
		          body,
		          32,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = memory_compare(
		          body,
		          "Plain body\r\n",
		          13 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		result = libpff_item_free(
		          &message,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_file_is_corrupted(
		          file,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		pff_test_synthetic_file_close(
		 &file,
		 &file_io_handle );

		pff_test_image_free(
		 &image );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( message != NULL )
	{
		libpff_item_free(
		 &message,
		 NULL );
	}
	if( item != NULL )
	{
		libpff_item_free(
		 &item,
		 NULL );
	}
	pff_test_synthetic_file_close(
	 &file,
	 &file_io_handle );
	pff_test_image_free(
	 &image );

	return( 0 );
}

/* Tests the items of the folder tree
 * Returns 1 if successful or 0 if not
 */
int pff_test_synthetic_file_folders(
     libpff_file_t *file )
{
	uint8_t name[ 64 ];

	libcerror_error_t *error   = NULL;
	libpff_item_t *folder      = NULL;
	libpff_item_t *inbox       = NULL;
	libpff_item_t *item        = NULL;
	libpff_item_t *root_folder = NULL;
	libpff_item_t *subtree     = NULL;
	uint32_t identifier        = 0;
	uint8_t folder_type        = 0;
	uint8_t item_type          = 0;
	int number_of_items        = 0;
	int result                 = 0;

	result = libpff_file_get_root_folder(
	          file,
	          &root_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_folder_get_number_of_sub_folders(
	          root_folder,
	          &number_of_items,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_folders",
	 number_of_items,
	 2 );

	result = libpff_folder_get_sub_folder_by_utf8_name(
	          root_folder,
	          (uint8_t *) "Top of Personal Folders",
	          23,
	          &subtree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_folder_get_sub_folder(
	          subtree,
	          0,
	          &inbox,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_get_identifier(
	          inbox,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) PFF_TEST_IMAGE_IDENTIFIER_INBOX_FOLDER );

	result = libpff_folder_get_utf8_name(
	          inbox,
	          name,
	          64,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = memory_compare(
	          name,
	          "Inbox",
	          6 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_folder_get_type(
	          inbox,
	          &folder_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "folder_type",
	 folder_type,
	 LIBPFF_ITEM_TYPE_EMAIL );

	result = libpff_folder_get_number_of_sub_messages(
	          inbox,
	          &number_of_items,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_messages",
	 number_of_items,
	 PFF_TEST_IMAGE_NUMBER_OF_MESSAGES );

	result = libpff_folder_get_number_of_sub_associated_contents(
	          inbox,
	          &number_of_items,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_associated_contents",
	 number_of_items,
	 1 );

	result = libpff_folder_get_sub_associated_content(
	          inbox,
	          0,
	          &item,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_get_identifier(
	          item,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) PFF_TEST_IMAGE_IDENTIFIER_ASSOCIATED_CONTENT );

	result = libpff_item_free(
	          &item,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_folder_get_unknowns(
	          inbox,
	          &item,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_get_number_of_record_sets(
	          item,
	          &number_of_items,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_record_sets",
	 number_of_items,
	 1 );

	result = libpff_item_free(
	          &item,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_folder_get_sub_message_by_utf8_name(
	          inbox,
	          (uint8_t *) "plain",
	          5,
	          &item,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_get_identifier(
	          item,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) ( PFF_TEST_IMAGE_IDENTIFIER_FIRST_MESSAGE + 0x20 ) );

	result = libpff_item_get_type(
	          item,
	          &item_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "item_type",
	 item_type,
	 LIBPFF_ITEM_TYPE_EMAIL );

	result = libpff_item_free(
	          &item,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_folder_get_sub_folder(
	          subtree,
	          1,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_folder_get_type(
	          folder,
	          &folder_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "folder_type",
	 folder_type,
	 LIBPFF_ITEM_TYPE_CONTACT );

	result = libpff_folder_get_number_of_sub_messages(
	          folder,
	          &number_of_items,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_messages",
	 number_of_items,
	 0 );

	result = libpff_item_free(
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_free(
	          &inbox,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_free(
	          &subtree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_free(
	          &root_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( item != NULL )
	{
		libpff_item_free(
		 &item,
		 NULL );
	}
	if( folder != NULL )
	{
		libpff_item_free(
		 &folder,
		 NULL );
	}
	if( inbox != NULL )
	{
		libpff_item_free(
		 &inbox,
		 NULL );
	}
	if( subtree != NULL )
	{
		libpff_item_free(
		 &subtree,
		 NULL );
	}
	if( root_folder != NULL )
	{
		libpff_item_free(
		 &root_folder,
		 NULL );
	}
	return( 0 );
}

/* Retrieves a record entry of the first record set of an item
 * Returns 1 if successful, 0 if not available or -1 on error
 */
int pff_test_synthetic_file_get_record_entry(
     libpff_item_t *item,
     uint32_t entry_type,
     libpff_record_entry_t **record_entry,
     libcerror_error_t **error )
{
	libpff_record_set_t *record_set = NULL;
	int result                      = 0;

	if( libpff_item_get_record_set_by_index(
	     item,
	     0,
	     &record_set,
	     error ) != 1 )
	{
		return( -1 );
	}
	result = libpff_record_set_get_entry_by_type(
	          record_set,
	          entry_type,
	          0,
	          record_entry,
	          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
	          error );

	if( libpff_record_set_free(
	     &record_set,
	     NULL ) != 1 )
	{
		return( -1 );
	}
	return( result );
}

/* Tests the values of a message and their value types
 * Returns 1 if successful or 0 if not
 */
int pff_test_synthetic_file_message_values(
     libpff_file_t *file )
{
	uint8_t data[ 64 ];

	libcerror_error_t *error            = NULL;
	libpff_item_t *message              = NULL;
	uint8_t *value_data                 = NULL;
	libpff_multi_value_t *multi_value   = NULL;
	libpff_record_entry_t *record_entry = NULL;
	double value_floating_point         = 0.0;
	size64_t value_size64               = 0;
	size_t value_data_size              = 0;
	size_t value_size                   = 0;
	uint64_t value_64bit                = 0;
	uint32_t value_32bit                = 0;
	uint32_t value_type                 = 0;
	uint16_t value_16bit                = 0;
	uint8_t value_boolean               = 0;
	int number_of_values                = 0;
	int result                          = 0;

	result = pff_test_synthetic_file_get_message(
	          file,
	          0,
	          &message,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x6000,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_data_as_16bit_integer(
	          record_entry,
	          &value_16bit,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "value_16bit",
	 value_16bit,
	 5 );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x6001,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_data_as_64bit_integer(
	          record_entry,
	          &value_64bit,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "value_64bit",
	 value_64bit,
	 (uint64_t) 6 );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x6002,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_data_as_floating_point(
	          record_entry,
	          &value_floating_point,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_FLOAT(
	 "value_floating_point",
	 value_floating_point,
	 1.5 );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x6003,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_data_as_floating_point(
	          record_entry,
	          &value_floating_point,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_FLOAT(
	 "value_floating_point",
	 value_floating_point,
	 1.5 );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x6006,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* An error code cannot be retrieved as an integer
	 */
	result = libpff_record_entry_get_data_as_32bit_integer(
	          record_entry,
	          &value_32bit,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x6007,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_data_as_guid(
	          record_entry,
	          data,
	          16,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data[ 15 ]",
	 data[ 15 ],
	 0x0f );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x6008,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_data_as_utf8_string(
	          record_entry,
	          data,
	          64,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = memory_compare(
	          data,
	          "ascii",
	          6 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x6010,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_data_as_boolean(
	          record_entry,
	          &value_boolean,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "value_boolean",
	 value_boolean,
	 1 );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x0e08,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_data_as_size(
	          record_entry,
	          &value_size64,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "value_size64",
	 (uint64_t) value_size64,
	 (uint64_t) 1234 );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x0039,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_data_as_filetime(
	          record_entry,
	          &value_64bit,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "value_64bit",
	 value_64bit,
	 (uint64_t) 0x01d0000000000000ULL );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Binary data with the size of a boolean cannot be retrieved as a boolean
	 */
	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x600e,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_data_as_boolean(
	          record_entry,
	          &value_boolean,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* An empty binary data value
	 */
	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x600f,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_value_type(
	          record_entry,
	          &value_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "value_type",
	 value_type,
	 (uint32_t) LIBPFF_VALUE_TYPE_BINARY_DATA );

	result = libpff_record_entry_get_data_size(
	          record_entry,
	          &value_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "value_data_size",
	 value_data_size,
	 (size_t) 0 );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x6009,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_multi_value(
	          record_entry,
	          &multi_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_multi_value_get_number_of_values(
	          multi_value,
	          &number_of_values,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_values",
	 number_of_values,
	 2 );

	result = libpff_multi_value_get_value_32bit(
	          multi_value,
	          1,
	          &value_32bit,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "value_32bit",
	 value_32bit,
	 (uint32_t) 2 );

	result = libpff_multi_value_free(
	          &multi_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x600a,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_multi_value(
	          record_entry,
	          &multi_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_multi_value_get_value(
	          multi_value,
	          1,
	          &value_type,
	          &value_data,
	          &value_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "value_type",
	 value_type,
	 (uint32_t) LIBPFF_VALUE_TYPE_STRING_ASCII );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "value_data_size",
	 value_data_size,
	 (size_t) 2 );

	result = memory_compare(
	          value_data,
	          "bc",
	          2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_multi_value_free(
	          &multi_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Date and time values of the message
	 */
	result = libpff_message_get_client_submit_time(
	          message,
	          &value_64bit,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "value_64bit",
	 value_64bit,
	 (uint64_t) 0x01d0000000000000ULL );

	result = libpff_message_get_entry_value_utf8_string(
	          message,
	          LIBPFF_ENTRY_TYPE_MESSAGE_SENDER_NAME,
	          data,
	          64,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = memory_compare(
	          data,
	          "Sender name",
	          12 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_message_get_html_body_size(
	          message,
	          &value_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "value_size",
	 value_size,
	 (size_t) 14 );

	result = libpff_message_get_html_body(
	          message,
	          data,
	          64,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = memory_compare(
	          data,
	          "<html></html>",
	          13 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_message_get_rtf_body_size(
	          message,
	          &value_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "value_size",
	 value_size,
	 (size_t) 13 );

	result = libpff_message_get_rtf_body(
	          message,
	          data,
	          value_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = memory_compare(
	          data,
	          "{\\rtf1 body}",
	          13 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_item_free(
	          &message,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( record_entry != NULL )
	{
		libpff_record_entry_free(
		 &record_entry,
		 NULL );
	}
	if( multi_value != NULL )
	{
		libpff_multi_value_free(
		 &multi_value,
		 NULL );
	}
	if( message != NULL )
	{
		libpff_item_free(
		 &message,
		 NULL );
	}
	return( 0 );
}

/* Tests the named properties of a message
 * Returns 1 if successful or 0 if not
 */
int pff_test_synthetic_file_named_properties(
     libpff_file_t *file )
{
	uint8_t data[ 64 ];

	libcerror_error_t *error                            = NULL;
	libpff_item_t *message                              = NULL;
	libpff_name_to_id_map_entry_t *name_to_id_map_entry = NULL;
	libpff_record_entry_t *record_entry                 = NULL;
	libpff_record_set_t *record_set                     = NULL;
	uint32_t number                                     = 0;
	uint32_t value_32bit                                = 0;
	uint8_t entry_type                                  = 0;
	int result                                          = 0;

	result = pff_test_synthetic_file_get_message(
	          file,
	          0,
	          &message,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A numeric named property is found by its name to id map number
	 */
	result = pff_test_synthetic_file_get_record_entry(
	          message,
	          0x8554,
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_data_as_32bit_integer(
	          record_entry,
	          &value_32bit,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "value_32bit",
	 value_32bit,
	 (uint32_t) 7 );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_get_record_set_by_index(
	          message,
	          0,
	          &record_set,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A string named property
	 */
	result = libpff_record_set_get_entry_by_utf8_name(
	          record_set,
	          (uint8_t *) "Keywords",
	          8,
	          0,
	          &record_entry,
	          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_name_to_id_map_entry(
	          record_entry,
	          &name_to_id_map_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_name_to_id_map_entry_get_type(
	          name_to_id_map_entry,
	          &entry_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "entry_type",
	 entry_type,
	 LIBPFF_NAME_TO_ID_MAP_ENTRY_TYPE_STRING );

	result = libpff_name_to_id_map_entry_get_utf8_string(
	          name_to_id_map_entry,
	          data,
	          64,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = memory_compare(
	          data,
	          "Keywords",
	          9 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A numeric named property of a specific class identifier
	 */
	result = libpff_record_set_get_entry_by_type(
	          record_set,
	          0x8005,
	          0,
	          &record_entry,
	          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_entry_get_name_to_id_map_entry(
	          record_entry,
	          &name_to_id_map_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_name_to_id_map_entry_get_number(
	          name_to_id_map_entry,
	          &number,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number",
	 number,
	 (uint32_t) 0x8005 );

	result = libpff_name_to_id_map_entry_get_guid(
	          name_to_id_map_entry,
	          data,
	          16,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data[ 1 ]",
	 data[ 1 ],
	 0x01 );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_record_set_free(
	          &record_set,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_free(
	          &message,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( record_entry != NULL )
	{
		libpff_record_entry_free(
		 &record_entry,
		 NULL );
	}
	if( record_set != NULL )
	{
		libpff_record_set_free(
		 &record_set,
		 NULL );
	}
	if( message != NULL )
	{
		libpff_item_free(
		 &message,
		 NULL );
	}
	return( 0 );
}

/* Tests the recipients and attachments of a message
 * Returns 1 if successful or 0 if not
 */
int pff_test_synthetic_file_attachments(
     libpff_file_t *file )
{
	int attachment_types[ PFF_TEST_IMAGE_NUMBER_OF_ATTACHMENTS ] = {
		LIBPFF_ATTACHMENT_TYPE_DATA,
		LIBPFF_ATTACHMENT_TYPE_ITEM,
		LIBPFF_ATTACHMENT_TYPE_REFERENCE,
		LIBPFF_ATTACHMENT_TYPE_DATA,
		LIBPFF_ATTACHMENT_TYPE_DATA };
	size64_t data_sizes[ PFF_TEST_IMAGE_NUMBER_OF_ATTACHMENTS ] = { 13, 0, 0, 2048, 8 };
	uint8_t buffer[ 2048 ];

	libbfio_handle_t *data_file_io_handle = NULL;
	libcerror_error_t *error              = NULL;
	libpff_item_t *attached_item          = NULL;
	libpff_item_t *attachment             = NULL;
	libpff_item_t *message                = NULL;
	libpff_item_t *recipients             = NULL;
	size64_t data_size                    = 0;
	ssize_t read_count                    = 0;
	off64_t offset                        = 0;
	uint8_t item_type                     = 0;
	int attachment_index                  = 0;
	int attachment_type                   = 0;
	int number_of_attachments             = 0;
	int number_of_sets                    = 0;
	int result                            = 0;

	result = pff_test_synthetic_file_get_message(
	          file,
	          0,
	          &message,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_message_get_recipients(
	          message,
	          &recipients,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_get_number_of_record_sets(
	          recipients,
	          &number_of_sets,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sets",
	 number_of_sets,
	 PFF_TEST_IMAGE_NUMBER_OF_RECIPIENTS );

	result = libpff_item_free(
	          &recipients,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_message_get_number_of_attachments(
	          message,
	          &number_of_attachments,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_attachments",
	 number_of_attachments,
	 PFF_TEST_IMAGE_NUMBER_OF_ATTACHMENTS );

	for( attachment_index = 0;
	     attachment_index < PFF_TEST_IMAGE_NUMBER_OF_ATTACHMENTS;
	     attachment_index++ )
	{
		result = libpff_message_get_attachment(
		          message,
		          attachment_index,
		          &attachment,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_attachment_get_type(
		          attachment,
		          &attachment_type,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "attachment_type",
		 attachment_type,
		 attachment_types[ attachment_index ] );

		if( attachment_type == LIBPFF_ATTACHMENT_TYPE_DATA )
		{
			result = libpff_attachment_get_data_size(
			          attachment,
			          &data_size,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "data_size",
			 (uint64_t) data_size,
			 (uint64_t) data_sizes[ attachment_index ] );

			offset = libpff_attachment_data_seek_offset(
			          attachment,
			          1,
			          SEEK_SET,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT64(
			 "offset",
			 (int64_t) offset,
			 (int64_t) 1 );

			read_count = libpff_attachment_data_read_buffer(
			              attachment,
			              buffer,
			              2048,
			              &error );

			PFF_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) ( data_sizes[ attachment_index ] - 1 ) );

			if( attachment_index == 3 )
			{
				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "buffer[ 1500 ]",
				 buffer[ 1500 ],
				 (uint8_t) ( 1501 & 0xff ) );
			}
			result = libpff_attachment_get_data_file_io_handle(
			          attachment,
			          &data_file_io_handle,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = libbfio_handle_open(
			          data_file_io_handle,
			          LIBBFIO_OPEN_READ,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = libbfio_handle_get_size(
			          data_file_io_handle,
			          &data_size,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "data_size",
			 (uint64_t) data_size,
			 (uint64_t) data_sizes[ attachment_index ] );

			result = libbfio_handle_free(
			          &data_file_io_handle,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		else if( attachment_type == LIBPFF_ATTACHMENT_TYPE_ITEM )
		{
			result = libpff_attachment_get_item(
			          attachment,
			          &attached_item,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = libpff_item_get_type(
			          attached_item,
			          &item_type,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "item_type",
			 item_type,
			 LIBPFF_ITEM_TYPE_EMAIL );

			result = libpff_message_get_plain_text_body(
			          attached_item,
			          buffer,
			          2048,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = memory_compare(
			          buffer,
			          "embedded body",
			          14 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );

			result = libpff_item_free(
			          &attached_item,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		result = libpff_item_free(
		          &attachment,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	result = libpff_item_free(
	          &message,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( data_file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &data_file_io_handle,
		 NULL );
	}
	if( attached_item != NULL )
	{
		libpff_item_free(
		 &attached_item,
		 NULL );
	}
	if( attachment != NULL )
	{
		libpff_item_free(
		 &attachment,
		 NULL );
	}
	if( recipients != NULL )
	{
		libpff_item_free(
		 &recipients,
		 NULL );
	}
	if( message != NULL )
	{
		libpff_item_free(
		 &message,
		 NULL );
	}
	return( 0 );
}

/* Tests recovering deleted items
 * Returns 1 if successful or 0 if not
 */
int pff_test_synthetic_file_recover(
     void )
{
	int types[ 3 ] = { PFF_TEST_IMAGE_TYPE_32BIT, PFF_TEST_IMAGE_TYPE_64BIT, PFF_TEST_IMAGE_TYPE_64BIT_4K_PAGE };

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_item_t *item              = NULL;
	pff_test_image_t *image          = NULL;
	uint8_t data[ 32 ];
	off64_t offset                   = 0;
	size64_t size                    = 0;
	uint32_t identifier              = 0;
	int number_of_items              = 0;
	int result                       = 0;
	int type_index                   = 0;

	for( type_index = 0;
	     type_index < 3;
	     type_index++ )
	{
		result = pff_test_image_initialize(
		          &image,
		          types[ type_index ],
		          PFF_TEST_IMAGE_FLAG_DELETED_ITEMS );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_synthetic_file_open(
		          &file,
		          &file_io_handle,
		          image->data,
		          image->data_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		/* The unit size of the 4k page allocation table is ambiguous in the documentation
		 */
		if( types[ type_index ] != PFF_TEST_IMAGE_TYPE_64BIT_4K_PAGE )
		{
			result = libpff_file_get_number_of_unallocated_blocks(
			          file,
			          LIBPFF_UNALLOCATED_BLOCK_TYPE_DATA,
			          &number_of_items,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "number_of_unallocated_blocks",
			 number_of_items,
			 1 );

			result = libpff_file_get_unallocated_block(
			          file,
			          LIBPFF_UNALLOCATED_BLOCK_TYPE_DATA,
			          0,
			          &offset,
			          &size,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "size",
			 (uint64_t) size,
			 (uint64_t) 4096 );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "offset",
			 (uint64_t) offset,
			 (uint64_t) image->unallocated_data_offset );
		}
		/* Without the allocation data the deleted message, of which the
		 * data block is only referenced by a deleted index node, is recovered
		 */
		result = libpff_file_recover_items(
		          file,
		          LIBPFF_RECOVERY_FLAG_IGNORE_ALLOCATION_DATA,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_file_get_number_of_recovered_items(
		          file,
		          &number_of_items,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_recovered_items",
		 number_of_items,
		 1 );

		result = libpff_file_get_recovered_item_by_index(
		          file,
		          0,
		          &item,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_item_get_identifier(
		          item,
		          &identifier,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "identifier",
		 identifier,
		 (uint32_t) PFF_TEST_IMAGE_IDENTIFIER_DELETED_MESSAGE );

		result = libpff_message_get_entry_value_utf8_string(
		          item,
		          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
		          data,
		          32,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = memory_compare(
		          data,
		          "Deleted A",
		          10 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		result = libpff_item_free(
		          &item,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		pff_test_synthetic_file_close(
		 &file,
		 &file_io_handle );

		pff_test_image_free(
		 &image );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( item != NULL )
	{
		libpff_item_free(
		 &item,
		 NULL );
	}
	pff_test_synthetic_file_close(
	 &file,
	 &file_io_handle );
	pff_test_image_free(
	 &image );

	return( 0 );
}

/* Performs an operation on a newly opened file
 * Returns 1 if successful or -1 if an operation did not succeed
 */
int pff_test_synthetic_file_operation(
     int operation,
     const uint8_t *data,
     size_t data_size,
     libcerror_error_t **error )
{
	uint16_t utf16_inbox[ 6 ] = { 'I', 'n', 'b', 'o', 'x', 0 };
	uint16_t utf16_plain[ 6 ] = { 'p', 'l', 'a', 'i', 'n', 0 };
	uint16_t utf16_buffer[ 32 ];
	uint8_t buffer[ 2048 ];

	libbfio_handle_t *data_file_io_handle = NULL;
	libbfio_handle_t *file_io_handle      = NULL;
	libpff_file_t *file                   = NULL;
	libpff_item_t *attachment             = NULL;
	libpff_item_t *item                   = NULL;
	libpff_item_t *sub_item               = NULL;
	libpff_item_t *sub_sub_item           = NULL;
	libpff_multi_value_t *multi_value     = NULL;
	libpff_record_entry_t *record_entry   = NULL;
	size64_t data_size64                  = 0;
	size_t value_size                     = 0;
	uint64_t value_64bit                  = 0;
	uint32_t value_32bit                  = 0;
	uint8_t item_type                     = 0;
	int attachment_index                  = 0;
	int attachment_type                   = 0;
	int number_of_items                   = 0;
	int number_of_sets                    = 0;
	int result                            = -1;

	if( pff_test_synthetic_file_open(
	     &file,
	     &file_io_handle,
	     data,
	     data_size,
	     error ) != 1 )
	{
		return( -1 );
	}
	switch( operation )
	{
		case 0:
			/* Only open and close
			 */
			break;

		case 1:
			/* The folder tree
			 */
			if( libpff_file_get_root_folder(
			     file,
			     &item,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_folder_get_sub_folder_by_utf8_name(
			     item,
			     (uint8_t *) "Top of Personal Folders",
			     23,
			     &sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_folder_get_sub_folder(
			     sub_item,
			     0,
			     &sub_sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_folder_get_number_of_sub_messages(
			     sub_sub_item,
			     &number_of_items,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_folder_get_number_of_sub_associated_contents(
			     sub_sub_item,
			     &number_of_items,
			     error ) != 1 )
			{
				goto on_error;
			}
			break;

		case 2:
			/* The values of a message
			 */
			if( pff_test_synthetic_file_get_message(
			     file,
			     0,
			     &item,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_item_get_type(
			     item,
			     &item_type,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_plain_text_body_size(
			     item,
			     &value_size,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_plain_text_body(
			     item,
			     buffer,
			     2048,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_rtf_body_size(
			     item,
			     &value_size,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_rtf_body(
			     item,
			     buffer,
			     value_size,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_html_body_size(
			     item,
			     &value_size,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_html_body(
			     item,
			     buffer,
			     2048,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_delivery_time(
			     item,
			     &value_64bit,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_creation_time(
			     item,
			     &value_64bit,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_modification_time(
			     item,
			     &value_64bit,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( pff_test_synthetic_file_get_record_entry(
			     item,
			     0x6009,
			     &record_entry,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_record_entry_get_multi_value(
			     record_entry,
			     &multi_value,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_multi_value_get_value_32bit(
			     multi_value,
			     1,
			     &value_32bit,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_recipients(
			     item,
			     &sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_item_get_number_of_record_sets(
			     sub_item,
			     &number_of_sets,
			     error ) != 1 )
			{
				goto on_error;
			}
			break;

		case 3:
			/* The attachments of a message
			 */
			if( pff_test_synthetic_file_get_message(
			     file,
			     0,
			     &item,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_number_of_attachments(
			     item,
			     &number_of_items,
			     error ) != 1 )
			{
				goto on_error;
			}
			for( attachment_index = 0;
			     attachment_index < number_of_items;
			     attachment_index++ )
			{
				if( libpff_message_get_attachment(
				     item,
				     attachment_index,
				     &attachment,
				     error ) != 1 )
				{
					goto on_error;
				}
				if( libpff_attachment_get_type(
				     attachment,
				     &attachment_type,
				     error ) != 1 )
				{
					goto on_error;
				}
				if( attachment_type == LIBPFF_ATTACHMENT_TYPE_DATA )
				{
					if( libpff_attachment_get_data_size(
					     attachment,
					     &data_size64,
					     error ) != 1 )
					{
						goto on_error;
					}
					if( libpff_attachment_data_read_buffer(
					     attachment,
					     buffer,
					     2048,
					     error ) == -1 )
					{
						goto on_error;
					}
					if( libpff_attachment_data_seek_offset(
					     attachment,
					     0,
					     SEEK_SET,
					     error ) == -1 )
					{
						goto on_error;
					}
					if( libpff_attachment_get_data_file_io_handle(
					     attachment,
					     &data_file_io_handle,
					     error ) != 1 )
					{
						goto on_error;
					}
					if( libbfio_handle_free(
					     &data_file_io_handle,
					     error ) != 1 )
					{
						goto on_error;
					}
				}
				else if( attachment_type == LIBPFF_ATTACHMENT_TYPE_ITEM )
				{
					if( libpff_attachment_get_item(
					     attachment,
					     &sub_item,
					     error ) != 1 )
					{
						goto on_error;
					}
					if( libpff_message_get_plain_text_body(
					     sub_item,
					     buffer,
					     2048,
					     error ) != 1 )
					{
						goto on_error;
					}
					if( libpff_message_get_recipients(
					     sub_item,
					     &sub_sub_item,
					     error ) != 1 )
					{
						goto on_error;
					}
					libpff_item_free(
					 &sub_sub_item,
					 NULL );
					libpff_item_free(
					 &sub_item,
					 NULL );
				}
				libpff_item_free(
				 &attachment,
				 NULL );
			}
			if( libpff_message_get_attachments(
			     item,
			     &sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_item_get_number_of_sub_items(
			     sub_item,
			     &number_of_items,
			     error ) != 1 )
			{
				goto on_error;
			}
			break;

		case 4:
			/* Recovery
			 */
			if( libpff_file_recover_items(
			     file,
			     LIBPFF_RECOVERY_FLAG_IGNORE_ALLOCATION_DATA,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_file_get_number_of_recovered_items(
			     file,
			     &number_of_items,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( number_of_items > 0 )
			{
				if( libpff_file_get_recovered_item_by_index(
				     file,
				     0,
				     &item,
				     error ) != 1 )
				{
					goto on_error;
				}
			}
			break;

		case 5:
			/* The message store, name to id map, root item and orphan items
			 */
			if( libpff_file_get_message_store(
			     file,
			     &item,
			     error ) == -1 )
			{
				goto on_error;
			}
			libpff_item_free(
			 &item,
			 NULL );

			if( libpff_file_get_name_to_id_map(
			     file,
			     &item,
			     error ) == -1 )
			{
				goto on_error;
			}
			libpff_item_free(
			 &item,
			 NULL );

			if( libpff_file_get_root_item(
			     file,
			     &item,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_item_get_number_of_sub_items(
			     item,
			     &number_of_items,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_item_get_sub_item(
			     item,
			     0,
			     &sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			libpff_item_free(
			 &sub_item,
			 NULL );
			libpff_item_free(
			 &item,
			 NULL );

			if( libpff_file_get_orphan_item_by_index(
			     file,
			     0,
			     &item,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_number_of_attachments(
			     item,
			     &number_of_items,
			     error ) != 1 )
			{
				goto on_error;
			}
			break;

		case 6:
			/* Items by name and unknowns
			 */
			if( libpff_file_get_item_by_identifier(
			     file,
			     PFF_TEST_IMAGE_IDENTIFIER_SUBTREE_FOLDER,
			     &item,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_folder_get_sub_folder_by_utf16_name(
			     item,
			     utf16_inbox,
			     5,
			     &sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_folder_get_utf16_name_size(
			     sub_item,
			     &value_size,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_folder_get_utf16_name(
			     sub_item,
			     utf16_buffer,
			     32,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_folder_get_unknowns(
			     sub_item,
			     &sub_sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			libpff_item_free(
			 &sub_sub_item,
			 NULL );

			if( libpff_folder_get_sub_message_by_utf16_name(
			     sub_item,
			     utf16_plain,
			     5,
			     &sub_sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			libpff_item_free(
			 &sub_sub_item,
			 NULL );

			if( libpff_folder_get_sub_message_by_utf8_name(
			     sub_item,
			     (uint8_t *) "plain",
			     5,
			     &sub_sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			libpff_item_free(
			 &sub_sub_item,
			 NULL );

			if( libpff_folder_get_sub_message(
			     sub_item,
			     0,
			     &sub_sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_entry_value_utf16_string_size(
			     sub_sub_item,
			     LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			     &value_size,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_message_get_entry_value_utf16_string(
			     sub_sub_item,
			     LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			     utf16_buffer,
			     32,
			     error ) != 1 )
			{
				goto on_error;
			}
			libpff_item_free(
			 &sub_sub_item,
			 NULL );

			if( libpff_folder_get_sub_associated_content(
			     sub_item,
			     0,
			     &sub_sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			libpff_item_free(
			 &sub_sub_item,
			 NULL );

			if( libpff_folder_get_sub_messages(
			     sub_item,
			     &sub_sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			libpff_item_free(
			 &sub_sub_item,
			 NULL );

			if( libpff_folder_get_sub_associated_contents(
			     sub_item,
			     &sub_sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			libpff_item_free(
			 &sub_sub_item,
			 NULL );

			if( libpff_folder_get_sub_folders(
			     item,
			     &sub_sub_item,
			     error ) != 1 )
			{
				goto on_error;
			}
			if( libpff_item_get_number_of_sub_items(
			     sub_sub_item,
			     &number_of_items,
			     error ) != 1 )
			{
				goto on_error;
			}
			break;

		default:
			break;
	}
	result = 1;

on_error:
	if( record_entry != NULL )
	{
		libpff_record_entry_free(
		 &record_entry,
		 NULL );
	}
	if( multi_value != NULL )
	{
		libpff_multi_value_free(
		 &multi_value,
		 NULL );
	}
	if( data_file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &data_file_io_handle,
		 NULL );
	}
	if( sub_sub_item != NULL )
	{
		libpff_item_free(
		 &sub_sub_item,
		 NULL );
	}
	if( sub_item != NULL )
	{
		libpff_item_free(
		 &sub_item,
		 NULL );
	}
	if( attachment != NULL )
	{
		libpff_item_free(
		 &attachment,
		 NULL );
	}
	if( item != NULL )
	{
		libpff_item_free(
		 &item,
		 NULL );
	}
	pff_test_synthetic_file_close(
	 &file,
	 &file_io_handle );

	return( result );
}

/* BEGIN of the functions that are called with failing reads and memory functions
 */
#define PFF_TEST_SYNTHETIC_FILE_TARGET_NONE	0
#define PFF_TEST_SYNTHETIC_FILE_TARGET_ROOT_FOLDER	1
#define PFF_TEST_SYNTHETIC_FILE_TARGET_SUBTREE_FOLDER	2
#define PFF_TEST_SYNTHETIC_FILE_TARGET_INBOX_FOLDER	3
#define PFF_TEST_SYNTHETIC_FILE_TARGET_MESSAGE	4
#define PFF_TEST_SYNTHETIC_FILE_TARGET_ASCII_MESSAGE	5
#define PFF_TEST_SYNTHETIC_FILE_TARGET_ATTACHMENT	6
#define PFF_TEST_SYNTHETIC_FILE_TARGET_EMBEDDED_ATTACHMENT	7
#define PFF_TEST_SYNTHETIC_FILE_TARGET_LARGE_ATTACHMENT	8
#define PFF_TEST_SYNTHETIC_FILE_TARGET_RECIPIENTS	9
#define PFF_TEST_SYNTHETIC_FILE_TARGET_RECORD_ENTRY	10
#define PFF_TEST_SYNTHETIC_FILE_TARGET_MULTI_VALUE	11
#define PFF_TEST_SYNTHETIC_FILE_TARGET_NAMED_ENTRY	12
#define PFF_TEST_SYNTHETIC_FILE_TARGET_RECORD_SET	13
#define PFF_TEST_SYNTHETIC_FILE_TARGET_ORPHAN	14
#define PFF_TEST_SYNTHETIC_FILE_TARGET_REFERENCE_ATTACHMENT	15
#define PFF_TEST_SYNTHETIC_FILE_TARGET_UNICODE_MULTI_VALUE	16

/* The target of a range of function or call indexes
 */
typedef struct pff_test_synthetic_file_target_range pff_test_synthetic_file_target_range_t;

struct pff_test_synthetic_file_target_range
{
	/* The first index of the range
	 */
	int first_index;

	/* The target
	 */
	int target;
};

/* Determines the target of an index, the ranges are sorted by first index
 */
int pff_test_synthetic_file_get_range_target(
     const pff_test_synthetic_file_target_range_t *ranges,
     int number_of_ranges,
     int index )
{
	int range_index = 0;

	for( range_index = number_of_ranges - 1;
	     range_index > 0;
	     range_index-- )
	{
		if( index >= ranges[ range_index ].first_index )
		{
			break;
		}
	}
	return( ranges[ range_index ].target );
}

#define PFF_TEST_SYNTHETIC_FILE_NUMBER_OF_FUNCTIONS	281

/* Determines the target of a function
 */
int pff_test_synthetic_file_get_target(
     int function_index )
{
	static const pff_test_synthetic_file_target_range_t ranges[ 25 ] = {
		{ 0, PFF_TEST_SYNTHETIC_FILE_TARGET_NONE },
		{ 25, PFF_TEST_SYNTHETIC_FILE_TARGET_ROOT_FOLDER },
		{ 32, PFF_TEST_SYNTHETIC_FILE_TARGET_INBOX_FOLDER },
		{ 39, PFF_TEST_SYNTHETIC_FILE_TARGET_MESSAGE },
		{ 46, PFF_TEST_SYNTHETIC_FILE_TARGET_ATTACHMENT },
		{ 53, PFF_TEST_SYNTHETIC_FILE_TARGET_RECIPIENTS },
		{ 60, PFF_TEST_SYNTHETIC_FILE_TARGET_ROOT_FOLDER },
		{ 73, PFF_TEST_SYNTHETIC_FILE_TARGET_SUBTREE_FOLDER },
		{ 85, PFF_TEST_SYNTHETIC_FILE_TARGET_INBOX_FOLDER },
		{ 97, PFF_TEST_SYNTHETIC_FILE_TARGET_SUBTREE_FOLDER },
		{ 100, PFF_TEST_SYNTHETIC_FILE_TARGET_INBOX_FOLDER },
		{ 104, PFF_TEST_SYNTHETIC_FILE_TARGET_MESSAGE },
		{ 120, PFF_TEST_SYNTHETIC_FILE_TARGET_ASCII_MESSAGE },
		{ 136, PFF_TEST_SYNTHETIC_FILE_TARGET_MESSAGE },
		{ 138, PFF_TEST_SYNTHETIC_FILE_TARGET_ORPHAN },
		{ 139, PFF_TEST_SYNTHETIC_FILE_TARGET_ATTACHMENT },
		{ 145, PFF_TEST_SYNTHETIC_FILE_TARGET_EMBEDDED_ATTACHMENT },
		{ 151, PFF_TEST_SYNTHETIC_FILE_TARGET_LARGE_ATTACHMENT },
		{ 157, PFF_TEST_SYNTHETIC_FILE_TARGET_REFERENCE_ATTACHMENT },
		{ 163, PFF_TEST_SYNTHETIC_FILE_TARGET_MESSAGE },
		{ 211, PFF_TEST_SYNTHETIC_FILE_TARGET_RECORD_SET },
		{ 216, PFF_TEST_SYNTHETIC_FILE_TARGET_RECORD_ENTRY },
		{ 250, PFF_TEST_SYNTHETIC_FILE_TARGET_MULTI_VALUE },
		{ 262, PFF_TEST_SYNTHETIC_FILE_TARGET_UNICODE_MULTI_VALUE },
		{ 274, PFF_TEST_SYNTHETIC_FILE_TARGET_NAMED_ENTRY } };

	return( pff_test_synthetic_file_get_range_target(
	         ranges,
	         25,
	         function_index ) );
}

/* Calls a function on its target
 * Returns 1 if successful, 0 if not available or -1 on error
 */
int pff_test_synthetic_file_call_function(
     pff_test_synthetic_file_context_t *context,
     int function_index,
     libcerror_error_t **error )
{
	static uint16_t utf16_inbox[ 6 ]    = { 'I', 'n', 'b', 'o', 'x', 0 };
	static uint16_t utf16_plain[ 6 ]    = { 'p', 'l', 'a', 'i', 'n', 0 };
	static uint16_t utf16_keywords[ 9 ] = { 'K', 'e', 'y', 'w', 'o', 'r', 'd', 's', 0 };
	int result                          = 0;

	switch( function_index )
	{
		case 0:
			result = libpff_file_get_size(
			          context->file,
			          &( context->size64 ),
			          error );
			break;

		case 1:
			result = libpff_file_get_content_type(
			          context->file,
			          &( context->value_8bit ),
			          error );
			break;

		case 2:
			result = libpff_file_get_type(
			          context->file,
			          &( context->value_8bit ),
			          error );
			break;

		case 3:
			result = libpff_file_get_encryption_type(
			          context->file,
			          &( context->value_8bit ),
			          error );
			break;

		case 4:
			result = libpff_file_get_ascii_codepage(
			          context->file,
			          &( context->value_int ),
			          error );
			break;

		case 5:
			result = libpff_file_set_ascii_codepage(
			          context->file,
			          LIBPFF_CODEPAGE_WINDOWS_1251,
			          error );
			break;

		case 6:
			result = ( libpff_file_is_corrupted(
			          context->file,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 7:
			result = libpff_file_get_number_of_unallocated_blocks(
			          context->file,
			          LIBPFF_UNALLOCATED_BLOCK_TYPE_DATA,
			          &( context->value_int ),
			          error );
			break;

		case 8:
			result = libpff_file_get_number_of_unallocated_blocks(
			          context->file,
			          LIBPFF_UNALLOCATED_BLOCK_TYPE_PAGE,
			          &( context->value_int ),
			          error );
			break;

		case 9:
			result = libpff_file_get_unallocated_block(
			          context->file,
			          LIBPFF_UNALLOCATED_BLOCK_TYPE_DATA,
			          0,
			          &( context->offset ),
			          &( context->size64 ),
			          error );
			break;

		case 10:
			result = libpff_file_recover_items(
			          context->file,
			          0,
			          error );
			break;

		case 11:
			result = libpff_file_recover_items(
			          context->file,
			          LIBPFF_RECOVERY_FLAG_IGNORE_ALLOCATION_DATA,
			          error );
			break;

		case 12:
			result = libpff_file_recover_items(
			          context->file,
			          LIBPFF_RECOVERY_FLAG_SCAN_FOR_FRAGMENTS,
			          error );
			break;

		case 13:
			result = libpff_file_recover_items(
			          context->file,
			          LIBPFF_RECOVERY_FLAG_IGNORE_ALLOCATION_DATA | LIBPFF_RECOVERY_FLAG_SCAN_FOR_FRAGMENTS,
			          error );
			break;

		case 14:
			result = libpff_file_get_number_of_recovered_items(
			          context->file,
			          &( context->value_int ),
			          error );
			break;

		case 15:
			result = libpff_file_get_number_of_orphan_items(
			          context->file,
			          &( context->value_int ),
			          error );
			break;

		case 16:
			result = libpff_file_get_orphan_item_by_index(
			          context->file,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 17:
			result = libpff_file_get_orphan_item(
			          context->file,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 18:
			result = libpff_file_get_root_item(
			          context->file,
			          &( context->sub_item ),
			          error );
			break;

		case 19:
			result = libpff_file_get_message_store(
			          context->file,
			          &( context->sub_item ),
			          error );
			break;

		case 20:
			result = libpff_file_get_name_to_id_map(
			          context->file,
			          &( context->sub_item ),
			          error );
			break;

		case 21:
			result = libpff_file_get_root_folder(
			          context->file,
			          &( context->sub_item ),
			          error );
			break;

		case 22:
			result = libpff_file_get_item_by_identifier(
			          context->file,
			          PFF_TEST_IMAGE_IDENTIFIER_FIRST_MESSAGE,
			          &( context->sub_item ),
			          error );
			break;

		case 23:
			result = libpff_file_signal_abort(
			          context->file,
			          error );
			break;

		case 24:
			result = ( libpff_file_close(
			          context->file,
			          error ) == 0 ) ? 1 : -1;
			break;

		case 25:
			result = libpff_item_get_identifier(
			          context->item,
			          &( context->value_32bit ),
			          error );
			break;

		case 26:
			result = libpff_item_get_number_of_record_sets(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 27:
			result = libpff_item_get_record_set_by_index(
			          context->item,
			          0,
			          &( context->record_set ),
			          error );
			break;

		case 28:
			result = libpff_item_get_number_of_entries(
			          context->item,
			          &( context->value_32bit ),
			          error );
			break;

		case 29:
			result = libpff_item_get_type(
			          context->item,
			          &( context->value_8bit ),
			          error );
			break;

		case 30:
			result = libpff_item_get_number_of_sub_items(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 31:
			result = libpff_item_get_sub_item(
			          context->item,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 32:
			result = libpff_item_get_identifier(
			          context->item,
			          &( context->value_32bit ),
			          error );
			break;

		case 33:
			result = libpff_item_get_number_of_record_sets(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 34:
			result = libpff_item_get_record_set_by_index(
			          context->item,
			          0,
			          &( context->record_set ),
			          error );
			break;

		case 35:
			result = libpff_item_get_number_of_entries(
			          context->item,
			          &( context->value_32bit ),
			          error );
			break;

		case 36:
			result = libpff_item_get_type(
			          context->item,
			          &( context->value_8bit ),
			          error );
			break;

		case 37:
			result = libpff_item_get_number_of_sub_items(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 38:
			result = libpff_item_get_sub_item(
			          context->item,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 39:
			result = libpff_item_get_identifier(
			          context->item,
			          &( context->value_32bit ),
			          error );
			break;

		case 40:
			result = libpff_item_get_number_of_record_sets(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 41:
			result = libpff_item_get_record_set_by_index(
			          context->item,
			          0,
			          &( context->record_set ),
			          error );
			break;

		case 42:
			result = libpff_item_get_number_of_entries(
			          context->item,
			          &( context->value_32bit ),
			          error );
			break;

		case 43:
			result = libpff_item_get_type(
			          context->item,
			          &( context->value_8bit ),
			          error );
			break;

		case 44:
			result = libpff_item_get_number_of_sub_items(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 45:
			result = libpff_item_get_sub_item(
			          context->item,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 46:
			result = libpff_item_get_identifier(
			          context->item,
			          &( context->value_32bit ),
			          error );
			break;

		case 47:
			result = libpff_item_get_number_of_record_sets(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 48:
			result = libpff_item_get_record_set_by_index(
			          context->item,
			          0,
			          &( context->record_set ),
			          error );
			break;

		case 49:
			result = libpff_item_get_number_of_entries(
			          context->item,
			          &( context->value_32bit ),
			          error );
			break;

		case 50:
			result = libpff_item_get_type(
			          context->item,
			          &( context->value_8bit ),
			          error );
			break;

		case 51:
			result = libpff_item_get_number_of_sub_items(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 52:
			result = libpff_item_get_sub_item(
			          context->item,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 53:
			result = libpff_item_get_identifier(
			          context->item,
			          &( context->value_32bit ),
			          error );
			break;

		case 54:
			result = libpff_item_get_number_of_record_sets(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 55:
			result = libpff_item_get_record_set_by_index(
			          context->item,
			          0,
			          &( context->record_set ),
			          error );
			break;

		case 56:
			result = libpff_item_get_number_of_entries(
			          context->item,
			          &( context->value_32bit ),
			          error );
			break;

		case 57:
			result = libpff_item_get_type(
			          context->item,
			          &( context->value_8bit ),
			          error );
			break;

		case 58:
			result = libpff_item_get_number_of_sub_items(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 59:
			result = libpff_item_get_sub_item(
			          context->item,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 60:
			result = libpff_item_get_sub_item_by_identifier(
			          context->item,
			          PFF_TEST_IMAGE_IDENTIFIER_SUBTREE_FOLDER,
			          &( context->sub_item ),
			          error );
			break;

		case 61:
			result = libpff_folder_get_type(
			          context->item,
			          &( context->value_8bit ),
			          error );
			break;

		case 62:
			result = libpff_folder_get_utf8_name_size(
			          context->item,
			          &( context->size ),
			          error );
			break;

		case 63:
			result = libpff_folder_get_utf8_name(
			          context->item,
			          context->data,
			          128,
			          error );
			break;

		case 64:
			result = libpff_folder_get_utf16_name_size(
			          context->item,
			          &( context->size ),
			          error );
			break;

		case 65:
			result = libpff_folder_get_utf16_name(
			          context->item,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 66:
			result = libpff_folder_get_number_of_sub_folders(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 67:
			result = libpff_folder_get_sub_folders(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 68:
			result = libpff_folder_get_number_of_sub_messages(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 69:
			result = libpff_folder_get_sub_messages(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 70:
			result = libpff_folder_get_number_of_sub_associated_contents(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 71:
			result = libpff_folder_get_sub_associated_contents(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 72:
			result = libpff_folder_get_unknowns(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 73:
			result = libpff_folder_get_type(
			          context->item,
			          &( context->value_8bit ),
			          error );
			break;

		case 74:
			result = libpff_folder_get_utf8_name_size(
			          context->item,
			          &( context->size ),
			          error );
			break;

		case 75:
			result = libpff_folder_get_utf8_name(
			          context->item,
			          context->data,
			          128,
			          error );
			break;

		case 76:
			result = libpff_folder_get_utf16_name_size(
			          context->item,
			          &( context->size ),
			          error );
			break;

		case 77:
			result = libpff_folder_get_utf16_name(
			          context->item,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 78:
			result = libpff_folder_get_number_of_sub_folders(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 79:
			result = libpff_folder_get_sub_folders(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 80:
			result = libpff_folder_get_number_of_sub_messages(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 81:
			result = libpff_folder_get_sub_messages(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 82:
			result = libpff_folder_get_number_of_sub_associated_contents(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 83:
			result = libpff_folder_get_sub_associated_contents(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 84:
			result = libpff_folder_get_unknowns(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 85:
			result = libpff_folder_get_type(
			          context->item,
			          &( context->value_8bit ),
			          error );
			break;

		case 86:
			result = libpff_folder_get_utf8_name_size(
			          context->item,
			          &( context->size ),
			          error );
			break;

		case 87:
			result = libpff_folder_get_utf8_name(
			          context->item,
			          context->data,
			          128,
			          error );
			break;

		case 88:
			result = libpff_folder_get_utf16_name_size(
			          context->item,
			          &( context->size ),
			          error );
			break;

		case 89:
			result = libpff_folder_get_utf16_name(
			          context->item,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 90:
			result = libpff_folder_get_number_of_sub_folders(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 91:
			result = libpff_folder_get_sub_folders(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 92:
			result = libpff_folder_get_number_of_sub_messages(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 93:
			result = libpff_folder_get_sub_messages(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 94:
			result = libpff_folder_get_number_of_sub_associated_contents(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 95:
			result = libpff_folder_get_sub_associated_contents(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 96:
			result = libpff_folder_get_unknowns(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 97:
			result = libpff_folder_get_sub_folder(
			          context->item,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 98:
			result = libpff_folder_get_sub_folder_by_utf8_name(
			          context->item,
			          (uint8_t *) "Inbox",
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 99:
			result = libpff_folder_get_sub_folder_by_utf16_name(
			          context->item,
			          utf16_inbox,
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 100:
			result = libpff_folder_get_sub_message(
			          context->item,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 101:
			result = libpff_folder_get_sub_message_by_utf8_name(
			          context->item,
			          (uint8_t *) "plain",
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 102:
			result = libpff_folder_get_sub_message_by_utf16_name(
			          context->item,
			          utf16_plain,
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 103:
			result = libpff_folder_get_sub_associated_content(
			          context->item,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 104:
			result = libpff_message_get_entry_value_utf8_string_size(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          &( context->size ),
			          error );
			break;

		case 105:
			result = libpff_message_get_entry_value_utf8_string(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          context->data,
			          128,
			          error );
			break;

		case 106:
			result = libpff_message_get_entry_value_utf16_string_size(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          &( context->size ),
			          error );
			break;

		case 107:
			result = libpff_message_get_entry_value_utf16_string(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 108:
			result = libpff_message_get_client_submit_time(
			          context->item,
			          &( context->value_64bit ),
			          error );
			break;

		case 109:
			result = libpff_message_get_delivery_time(
			          context->item,
			          &( context->value_64bit ),
			          error );
			break;

		case 110:
			result = libpff_message_get_creation_time(
			          context->item,
			          &( context->value_64bit ),
			          error );
			break;

		case 111:
			result = libpff_message_get_modification_time(
			          context->item,
			          &( context->value_64bit ),
			          error );
			break;

		case 112:
			result = libpff_message_get_number_of_attachments(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 113:
			result = libpff_message_get_recipients(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 114:
			result = libpff_message_get_plain_text_body_size(
			          context->item,
			          &( context->size ),
			          error );
			break;

		case 115:
			result = libpff_message_get_plain_text_body(
			          context->item,
			          context->data,
			          128,
			          error );
			break;

		case 116:
			result = libpff_message_get_html_body_size(
			          context->item,
			          &( context->size ),
			          error );
			break;

		case 117:
			result = libpff_message_get_html_body(
			          context->item,
			          context->data,
			          128,
			          error );
			break;

		case 118:
			result = libpff_message_get_rtf_body_size(
			          context->item,
			          &( context->size ),
			          error );
			break;

		case 119:
			result = libpff_message_get_rtf_body(
			          context->item,
			          context->data,
			          128,
			          error );
			break;

		case 120:
			result = libpff_message_get_entry_value_utf8_string_size(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          &( context->size ),
			          error );
			break;

		case 121:
			result = libpff_message_get_entry_value_utf8_string(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          context->data,
			          128,
			          error );
			break;

		case 122:
			result = libpff_message_get_entry_value_utf16_string_size(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          &( context->size ),
			          error );
			break;

		case 123:
			result = libpff_message_get_entry_value_utf16_string(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 124:
			result = libpff_message_get_client_submit_time(
			          context->item,
			          &( context->value_64bit ),
			          error );
			break;

		case 125:
			result = libpff_message_get_delivery_time(
			          context->item,
			          &( context->value_64bit ),
			          error );
			break;

		case 126:
			result = libpff_message_get_creation_time(
			          context->item,
			          &( context->value_64bit ),
			          error );
			break;

		case 127:
			result = libpff_message_get_modification_time(
			          context->item,
			          &( context->value_64bit ),
			          error );
			break;

		case 128:
			result = libpff_message_get_number_of_attachments(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 129:
			result = libpff_message_get_recipients(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 130:
			result = libpff_message_get_plain_text_body_size(
			          context->item,
			          &( context->size ),
			          error );
			break;

		case 131:
			result = libpff_message_get_plain_text_body(
			          context->item,
			          context->data,
			          128,
			          error );
			break;

		case 132:
			result = libpff_message_get_html_body_size(
			          context->item,
			          &( context->size ),
			          error );
			break;

		case 133:
			result = libpff_message_get_html_body(
			          context->item,
			          context->data,
			          128,
			          error );
			break;

		case 134:
			result = libpff_message_get_rtf_body_size(
			          context->item,
			          &( context->size ),
			          error );
			break;

		case 135:
			result = libpff_message_get_rtf_body(
			          context->item,
			          context->data,
			          128,
			          error );
			break;

		case 136:
			result = libpff_message_get_attachment(
			          context->item,
			          1,
			          &( context->sub_item ),
			          error );
			break;

		case 137:
			result = libpff_message_get_attachments(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 138:
			result = libpff_message_get_number_of_attachments(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 139:
			result = libpff_attachment_get_type(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 140:
			result = libpff_attachment_get_data_size(
			          context->item,
			          &( context->size64 ),
			          error );
			break;

		case 141:
			result = ( libpff_attachment_data_read_buffer(
			          context->item,
			          context->data,
			          128,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 142:
			result = ( libpff_attachment_data_seek_offset(
			          context->item,
			          1,
			          SEEK_SET,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 143:
			result = libpff_attachment_get_data_file_io_handle(
			          context->item,
			          &( context->data_file_io_handle ),
			          error );
			break;

		case 144:
			result = libpff_attachment_get_item(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 145:
			result = libpff_attachment_get_type(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 146:
			result = libpff_attachment_get_data_size(
			          context->item,
			          &( context->size64 ),
			          error );
			break;

		case 147:
			result = ( libpff_attachment_data_read_buffer(
			          context->item,
			          context->data,
			          128,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 148:
			result = ( libpff_attachment_data_seek_offset(
			          context->item,
			          1,
			          SEEK_SET,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 149:
			result = libpff_attachment_get_data_file_io_handle(
			          context->item,
			          &( context->data_file_io_handle ),
			          error );
			break;

		case 150:
			result = libpff_attachment_get_item(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 151:
			result = libpff_attachment_get_type(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 152:
			result = libpff_attachment_get_data_size(
			          context->item,
			          &( context->size64 ),
			          error );
			break;

		case 153:
			result = ( libpff_attachment_data_read_buffer(
			          context->item,
			          context->data,
			          128,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 154:
			result = ( libpff_attachment_data_seek_offset(
			          context->item,
			          1,
			          SEEK_SET,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 155:
			result = libpff_attachment_get_data_file_io_handle(
			          context->item,
			          &( context->data_file_io_handle ),
			          error );
			break;

		case 156:
			result = libpff_attachment_get_item(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 157:
			result = libpff_attachment_get_type(
			          context->item,
			          &( context->value_int ),
			          error );
			break;

		case 158:
			result = libpff_attachment_get_data_size(
			          context->item,
			          &( context->size64 ),
			          error );
			break;

		case 159:
			result = ( libpff_attachment_data_read_buffer(
			          context->item,
			          context->data,
			          128,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 160:
			result = ( libpff_attachment_data_seek_offset(
			          context->item,
			          1,
			          SEEK_SET,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 161:
			result = libpff_attachment_get_data_file_io_handle(
			          context->item,
			          &( context->data_file_io_handle ),
			          error );
			break;

		case 162:
			result = libpff_attachment_get_item(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 163:
			result = libpff_item_get_value_type(
			          context->item,
			          0,
			          0x0037,
			          &( context->value_32bit ),
			          0,
			          error );
			break;

		case 164:
			result = libpff_item_get_entry_value(
			          context->item,
			          0,
			          0x0037,
			          &( context->value_32bit ),
			          &( context->value_data ),
			          &( context->size ),
			          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
			          error );
			break;

		case 165:
			result = libpff_item_get_entry_value_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_32bit ),
			          &( context->value_data ),
			          &( context->size ),
			          error );
			break;

		case 166:
			result = libpff_item_get_entry_value_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_32bit ),
			          &( context->value_data ),
			          &( context->size ),
			          error );
			break;

		case 167:
			result = libpff_item_get_entry_value_boolean(
			          context->item,
			          0,
			          0x6010,
			          &( context->value_8bit ),
			          0,
			          error );
			break;

		case 168:
			result = libpff_item_get_entry_value_boolean_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_8bit ),
			          error );
			break;

		case 169:
			result = libpff_item_get_entry_value_boolean_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_8bit ),
			          error );
			break;

		case 170:
			result = libpff_item_get_entry_value_16bit(
			          context->item,
			          0,
			          0x6000,
			          &( context->value_16bit ),
			          0,
			          error );
			break;

		case 171:
			result = libpff_item_get_entry_value_16bit_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_16bit ),
			          error );
			break;

		case 172:
			result = libpff_item_get_entry_value_16bit_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_16bit ),
			          error );
			break;

		case 173:
			result = libpff_item_get_entry_value_32bit(
			          context->item,
			          0,
			          0x0017,
			          &( context->value_32bit ),
			          0,
			          error );
			break;

		case 174:
			result = libpff_item_get_entry_value_32bit_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_32bit ),
			          error );
			break;

		case 175:
			result = libpff_item_get_entry_value_32bit_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_32bit ),
			          error );
			break;

		case 176:
			result = libpff_item_get_entry_value_64bit(
			          context->item,
			          0,
			          0x6001,
			          &( context->value_64bit ),
			          0,
			          error );
			break;

		case 177:
			result = libpff_item_get_entry_value_64bit_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_64bit ),
			          error );
			break;

		case 178:
			result = libpff_item_get_entry_value_64bit_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_64bit ),
			          error );
			break;

		case 179:
			result = libpff_item_get_entry_value_filetime(
			          context->item,
			          0,
			          0x0039,
			          &( context->value_64bit ),
			          0,
			          error );
			break;

		case 180:
			result = libpff_item_get_entry_value_filetime_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_64bit ),
			          error );
			break;

		case 181:
			result = libpff_item_get_entry_value_filetime_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_64bit ),
			          error );
			break;

		case 182:
			result = libpff_item_get_entry_value_size(
			          context->item,
			          0,
			          0x0e08,
			          &( context->size ),
			          0,
			          error );
			break;

		case 183:
			result = libpff_item_get_entry_value_size_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->size ),
			          error );
			break;

		case 184:
			result = libpff_item_get_entry_value_size_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          &( context->size ),
			          error );
			break;

		case 185:
			result = libpff_item_get_entry_value_floating_point(
			          context->item,
			          0,
			          0x6002,
			          &( context->value_double ),
			          0,
			          error );
			break;

		case 186:
			result = libpff_item_get_entry_value_floating_point_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_double ),
			          error );
			break;

		case 187:
			result = libpff_item_get_entry_value_floating_point_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_double ),
			          error );
			break;

		case 188:
			result = libpff_item_get_entry_value_utf8_string_size(
			          context->item,
			          0,
			          0x0037,
			          &( context->size ),
			          0,
			          error );
			break;

		case 189:
			result = libpff_item_get_entry_value_utf8_string_size_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->size ),
			          error );
			break;

		case 190:
			result = libpff_item_get_entry_value_utf8_string_size_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          &( context->size ),
			          error );
			break;

		case 191:
			result = libpff_item_get_entry_value_utf8_string(
			          context->item,
			          0,
			          0x0037,
			          context->data,
			          128,
			          0,
			          error );
			break;

		case 192:
			result = libpff_item_get_entry_value_utf8_string_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          context->data,
			          128,
			          error );
			break;

		case 193:
			result = libpff_item_get_entry_value_utf8_string_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          context->data,
			          128,
			          error );
			break;

		case 194:
			result = libpff_item_get_entry_value_utf16_string_size(
			          context->item,
			          0,
			          0x0037,
			          &( context->size ),
			          0,
			          error );
			break;

		case 195:
			result = libpff_item_get_entry_value_utf16_string_size_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->size ),
			          error );
			break;

		case 196:
			result = libpff_item_get_entry_value_utf16_string_size_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          &( context->size ),
			          error );
			break;

		case 197:
			result = libpff_item_get_entry_value_utf16_string(
			          context->item,
			          0,
			          0x0037,
			          context->utf16_data,
			          64,
			          0,
			          error );
			break;

		case 198:
			result = libpff_item_get_entry_value_utf16_string_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 199:
			result = libpff_item_get_entry_value_utf16_string_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 200:
			result = libpff_item_get_entry_value_binary_data_size(
			          context->item,
			          0,
			          0x0071,
			          &( context->size ),
			          0,
			          error );
			break;

		case 201:
			result = libpff_item_get_entry_value_binary_data_size_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->size ),
			          error );
			break;

		case 202:
			result = libpff_item_get_entry_value_binary_data_size_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          &( context->size ),
			          error );
			break;

		case 203:
			result = libpff_item_get_entry_value_binary_data(
			          context->item,
			          0,
			          0x0071,
			          context->data,
			          128,
			          0,
			          error );
			break;

		case 204:
			result = libpff_item_get_entry_value_binary_data_by_utf8_name(
			          context->item,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          context->data,
			          128,
			          error );
			break;

		case 205:
			result = libpff_item_get_entry_value_binary_data_by_utf16_name(
			          context->item,
			          0,
			          utf16_keywords,
			          8,
			          context->data,
			          128,
			          error );
			break;

		case 206:
			result = libpff_item_get_entry_value_guid(
			          context->item,
			          0,
			          0x6007,
			          context->data,
			          16,
			          0,
			          error );
			break;

		case 207:
			result = libpff_item_get_entry_multi_value(
			          context->item,
			          0,
			          0x6009,
			          &( context->multi_value ),
			          0,
			          error );
			break;

		case 208:
			result = libpff_item_get_number_of_sets(
			          context->item,
			          &( context->value_32bit ),
			          error );
			break;

		case 209:
			result = libpff_item_get_entry_type(
			          context->item,
			          0,
			          1,
			          &( context->value_32bit ),
			          &( context->value_32bit2 ),
			          &( context->name_to_id_map_entry ),
			          error );
			break;

		case 210:
			result = libpff_item_clone(
			          &( context->sub_item ),
			          context->item,
			          error );
			break;

		case 211:
			result = libpff_record_set_get_number_of_entries(
			          context->record_set,
			          &( context->value_int ),
			          error );
			break;

		case 212:
			result = libpff_record_set_get_entry_by_index(
			          context->record_set,
			          0,
			          &( context->record_entry ),
			          error );
			break;

		case 213:
			result = libpff_record_set_get_entry_by_type(
			          context->record_set,
			          0x8554,
			          0,
			          &( context->record_entry ),
			          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
			          error );
			break;

		case 214:
			result = libpff_record_set_get_entry_by_utf8_name(
			          context->record_set,
			          (uint8_t *) "Keywords",
			          8,
			          0,
			          &( context->record_entry ),
			          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
			          error );
			break;

		case 215:
			result = libpff_record_set_get_entry_by_utf16_name(
			          context->record_set,
			          utf16_keywords,
			          8,
			          0,
			          &( context->record_entry ),
			          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
			          error );
			break;

		case 216:
			result = libpff_record_entry_get_entry_type(
			          context->record_entry,
			          &( context->value_32bit ),
			          error );
			break;

		case 217:
			result = libpff_record_entry_get_value_type(
			          context->record_entry,
			          &( context->value_32bit ),
			          error );
			break;

		case 218:
			result = libpff_record_entry_get_name_to_id_map_entry(
			          context->record_entry,
			          &( context->name_to_id_map_entry ),
			          error );
			break;

		case 219:
			result = libpff_record_entry_get_data_size(
			          context->record_entry,
			          &( context->size ),
			          error );
			break;

		case 220:
			result = libpff_record_entry_get_data(
			          context->record_entry,
			          context->data,
			          128,
			          error );
			break;

		case 221:
			result = libpff_record_entry_get_data_as_boolean(
			          context->record_entry,
			          &( context->value_8bit ),
			          error );
			break;

		case 222:
			result = libpff_record_entry_get_data_as_16bit_integer(
			          context->record_entry,
			          &( context->value_16bit ),
			          error );
			break;

		case 223:
			result = libpff_record_entry_get_data_as_32bit_integer(
			          context->record_entry,
			          &( context->value_32bit ),
			          error );
			break;

		case 224:
			result = libpff_record_entry_get_data_as_64bit_integer(
			          context->record_entry,
			          &( context->value_64bit ),
			          error );
			break;

		case 225:
			result = libpff_record_entry_get_data_as_filetime(
			          context->record_entry,
			          &( context->value_64bit ),
			          error );
			break;

		case 226:
			result = libpff_record_entry_get_data_as_floatingtime(
			          context->record_entry,
			          &( context->value_64bit ),
			          error );
			break;

		case 227:
			result = libpff_record_entry_get_data_as_size(
			          context->record_entry,
			          &( context->size64 ),
			          error );
			break;

		case 228:
			result = libpff_record_entry_get_data_as_floating_point(
			          context->record_entry,
			          &( context->value_double ),
			          error );
			break;

		case 229:
			result = libpff_record_entry_get_data_as_utf8_string_size(
			          context->record_entry,
			          &( context->size ),
			          error );
			break;

		case 230:
			result = libpff_record_entry_get_data_as_utf8_string(
			          context->record_entry,
			          context->data,
			          128,
			          error );
			break;

		case 231:
			result = libpff_record_entry_get_data_as_utf16_string_size(
			          context->record_entry,
			          &( context->size ),
			          error );
			break;

		case 232:
			result = libpff_record_entry_get_data_as_utf16_string(
			          context->record_entry,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 233:
			result = libpff_record_entry_get_data_as_guid(
			          context->record_entry,
			          context->data,
			          16,
			          error );
			break;

		case 234:
			result = libpff_record_entry_get_multi_value(
			          context->record_entry,
			          &( context->multi_value ),
			          error );
			break;

		case 235:
			result = libpff_record_entry_get_value_data_size(
			          context->record_entry,
			          &( context->size ),
			          error );
			break;

		case 236:
			result = libpff_record_entry_copy_value_data(
			          context->record_entry,
			          context->data,
			          128,
			          error );
			break;

		case 237:
			result = libpff_record_entry_get_value_boolean(
			          context->record_entry,
			          &( context->value_8bit ),
			          error );
			break;

		case 238:
			result = libpff_record_entry_get_value_16bit(
			          context->record_entry,
			          &( context->value_16bit ),
			          error );
			break;

		case 239:
			result = libpff_record_entry_get_value_32bit(
			          context->record_entry,
			          &( context->value_32bit ),
			          error );
			break;

		case 240:
			result = libpff_record_entry_get_value_64bit(
			          context->record_entry,
			          &( context->value_64bit ),
			          error );
			break;

		case 241:
			result = libpff_record_entry_get_value_filetime(
			          context->record_entry,
			          &( context->value_64bit ),
			          error );
			break;

		case 242:
			result = libpff_record_entry_get_value_size(
			          context->record_entry,
			          &( context->size ),
			          error );
			break;

		case 243:
			result = libpff_record_entry_get_value_floating_point(
			          context->record_entry,
			          &( context->value_double ),
			          error );
			break;

		case 244:
			result = libpff_record_entry_get_value_utf8_string_size(
			          context->record_entry,
			          &( context->size ),
			          error );
			break;

		case 245:
			result = libpff_record_entry_get_value_utf8_string(
			          context->record_entry,
			          context->data,
			          128,
			          error );
			break;

		case 246:
			result = libpff_record_entry_get_value_utf16_string_size(
			          context->record_entry,
			          &( context->size ),
			          error );
			break;

		case 247:
			result = libpff_record_entry_get_value_utf16_string(
			          context->record_entry,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 248:
			result = ( libpff_record_entry_read_buffer(
			          context->record_entry,
			          context->data,
			          128,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 249:
			result = ( libpff_record_entry_seek_offset(
			          context->record_entry,
			          1,
			          SEEK_SET,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 250:
			result = libpff_multi_value_get_number_of_values(
			          context->multi_value,
			          &( context->value_int ),
			          error );
			break;

		case 251:
			result = libpff_multi_value_get_value(
			          context->multi_value,
			          1,
			          &( context->value_32bit ),
			          &( context->value_data ),
			          &( context->size ),
			          error );
			break;

		case 252:
			result = libpff_multi_value_get_value_32bit(
			          context->multi_value,
			          1,
			          &( context->value_32bit ),
			          error );
			break;

		case 253:
			result = libpff_multi_value_get_value_64bit(
			          context->multi_value,
			          1,
			          &( context->value_64bit ),
			          error );
			break;

		case 254:
			result = libpff_multi_value_get_value_filetime(
			          context->multi_value,
			          1,
			          &( context->value_64bit ),
			          error );
			break;

		case 255:
			result = libpff_multi_value_get_value_utf8_string_size(
			          context->multi_value,
			          1,
			          &( context->size ),
			          error );
			break;

		case 256:
			result = libpff_multi_value_get_value_utf8_string(
			          context->multi_value,
			          1,
			          context->data,
			          128,
			          error );
			break;

		case 257:
			result = libpff_multi_value_get_value_utf16_string_size(
			          context->multi_value,
			          1,
			          &( context->size ),
			          error );
			break;

		case 258:
			result = libpff_multi_value_get_value_utf16_string(
			          context->multi_value,
			          1,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 259:
			result = libpff_multi_value_get_value_binary_data_size(
			          context->multi_value,
			          1,
			          &( context->size ),
			          error );
			break;

		case 260:
			result = libpff_multi_value_get_value_binary_data(
			          context->multi_value,
			          1,
			          context->data,
			          128,
			          error );
			break;

		case 261:
			result = libpff_multi_value_get_value_guid(
			          context->multi_value,
			          1,
			          context->data,
			          16,
			          error );
			break;

		case 262:
			result = libpff_multi_value_get_number_of_values(
			          context->multi_value,
			          &( context->value_int ),
			          error );
			break;

		case 263:
			result = libpff_multi_value_get_value(
			          context->multi_value,
			          1,
			          &( context->value_32bit ),
			          &( context->value_data ),
			          &( context->size ),
			          error );
			break;

		case 264:
			result = libpff_multi_value_get_value_32bit(
			          context->multi_value,
			          1,
			          &( context->value_32bit ),
			          error );
			break;

		case 265:
			result = libpff_multi_value_get_value_64bit(
			          context->multi_value,
			          1,
			          &( context->value_64bit ),
			          error );
			break;

		case 266:
			result = libpff_multi_value_get_value_filetime(
			          context->multi_value,
			          1,
			          &( context->value_64bit ),
			          error );
			break;

		case 267:
			result = libpff_multi_value_get_value_utf8_string_size(
			          context->multi_value,
			          1,
			          &( context->size ),
			          error );
			break;

		case 268:
			result = libpff_multi_value_get_value_utf8_string(
			          context->multi_value,
			          1,
			          context->data,
			          128,
			          error );
			break;

		case 269:
			result = libpff_multi_value_get_value_utf16_string_size(
			          context->multi_value,
			          1,
			          &( context->size ),
			          error );
			break;

		case 270:
			result = libpff_multi_value_get_value_utf16_string(
			          context->multi_value,
			          1,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 271:
			result = libpff_multi_value_get_value_binary_data_size(
			          context->multi_value,
			          1,
			          &( context->size ),
			          error );
			break;

		case 272:
			result = libpff_multi_value_get_value_binary_data(
			          context->multi_value,
			          1,
			          context->data,
			          128,
			          error );
			break;

		case 273:
			result = libpff_multi_value_get_value_guid(
			          context->multi_value,
			          1,
			          context->data,
			          16,
			          error );
			break;

		case 274:
			result = libpff_name_to_id_map_entry_get_type(
			          context->name_to_id_map_entry,
			          &( context->value_8bit ),
			          error );
			break;

		case 275:
			result = libpff_name_to_id_map_entry_get_number(
			          context->name_to_id_map_entry,
			          &( context->value_32bit ),
			          error );
			break;

		case 276:
			result = libpff_name_to_id_map_entry_get_utf8_string_size(
			          context->name_to_id_map_entry,
			          &( context->size ),
			          error );
			break;

		case 277:
			result = libpff_name_to_id_map_entry_get_utf8_string(
			          context->name_to_id_map_entry,
			          context->data,
			          128,
			          error );
			break;

		case 278:
			result = libpff_name_to_id_map_entry_get_utf16_string_size(
			          context->name_to_id_map_entry,
			          &( context->size ),
			          error );
			break;

		case 279:
			result = libpff_name_to_id_map_entry_get_utf16_string(
			          context->name_to_id_map_entry,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 280:
			result = libpff_name_to_id_map_entry_get_guid(
			          context->name_to_id_map_entry,
			          context->data,
			          16,
			          error );
			break;

		default:
			result = -1;
			break;
	}
	return( result );
}

/* END of the functions that are called with failing reads and memory functions
 */

/* BEGIN of the functions that are called with invalid arguments
 */
#define PFF_TEST_SYNTHETIC_FILE_NUMBER_OF_INVALID_CALLS	420

/* Determines the target of an invalid call
 */
int pff_test_synthetic_file_get_invalid_call_target(
     int call_index )
{
	static const pff_test_synthetic_file_target_range_t ranges[ 15 ] = {
		{ 0, PFF_TEST_SYNTHETIC_FILE_TARGET_NONE },
		{ 47, PFF_TEST_SYNTHETIC_FILE_TARGET_ROOT_FOLDER },
		{ 97, PFF_TEST_SYNTHETIC_FILE_TARGET_INBOX_FOLDER },
		{ 98, PFF_TEST_SYNTHETIC_FILE_TARGET_SUBTREE_FOLDER },
		{ 110, PFF_TEST_SYNTHETIC_FILE_TARGET_INBOX_FOLDER },
		{ 126, PFF_TEST_SYNTHETIC_FILE_TARGET_MESSAGE },
		{ 169, PFF_TEST_SYNTHETIC_FILE_TARGET_ATTACHMENT },
		{ 182, PFF_TEST_SYNTHETIC_FILE_TARGET_EMBEDDED_ATTACHMENT },
		{ 183, PFF_TEST_SYNTHETIC_FILE_TARGET_MESSAGE },
		{ 287, PFF_TEST_SYNTHETIC_FILE_TARGET_RECORD_SET },
		{ 300, PFF_TEST_SYNTHETIC_FILE_TARGET_RECORD_ENTRY },
		{ 341, PFF_TEST_SYNTHETIC_FILE_TARGET_MULTI_VALUE },
		{ 342, PFF_TEST_SYNTHETIC_FILE_TARGET_RECORD_ENTRY },
		{ 375, PFF_TEST_SYNTHETIC_FILE_TARGET_MULTI_VALUE },
		{ 404, PFF_TEST_SYNTHETIC_FILE_TARGET_NAMED_ENTRY } };

	return( pff_test_synthetic_file_get_range_target(
	         ranges,
	         15,
	         call_index ) );
}

/* Calls a function with an invalid argument, or with an output argument that is already set
 * is_set_twice is set to 1 if the function needs to be called twice
 * Returns the result of the function
 */
int pff_test_synthetic_file_invalid_call(
     pff_test_synthetic_file_context_t *context,
     int call_index,
     int *is_set_twice,
     libcerror_error_t **error )
{
	static uint16_t utf16_inbox[ 6 ]    = { 'I', 'n', 'b', 'o', 'x', 0 };
	static uint16_t utf16_plain[ 6 ]    = { 'p', 'l', 'a', 'i', 'n', 0 };
	static uint16_t utf16_keywords[ 9 ] = { 'K', 'e', 'y', 'w', 'o', 'r', 'd', 's', 0 };
	int result                          = 0;

	*is_set_twice = 0;

	switch( call_index )
	{
		case 0:
			result = libpff_file_get_size(
			          context->file,
			          NULL,
			          error );
			break;

		case 1:
			result = libpff_file_get_size(
			          NULL,
			          &( context->size64 ),
			          error );
			break;

		case 2:
			result = libpff_file_get_content_type(
			          context->file,
			          NULL,
			          error );
			break;

		case 3:
			result = libpff_file_get_content_type(
			          NULL,
			          &( context->value_8bit ),
			          error );
			break;

		case 4:
			result = libpff_file_get_type(
			          context->file,
			          NULL,
			          error );
			break;

		case 5:
			result = libpff_file_get_type(
			          NULL,
			          &( context->value_8bit ),
			          error );
			break;

		case 6:
			result = libpff_file_get_encryption_type(
			          context->file,
			          NULL,
			          error );
			break;

		case 7:
			result = libpff_file_get_encryption_type(
			          NULL,
			          &( context->value_8bit ),
			          error );
			break;

		case 8:
			result = libpff_file_get_ascii_codepage(
			          context->file,
			          NULL,
			          error );
			break;

		case 9:
			result = libpff_file_get_ascii_codepage(
			          NULL,
			          &( context->value_int ),
			          error );
			break;

		case 10:
			result = libpff_file_set_ascii_codepage(
			          NULL,
			          LIBPFF_CODEPAGE_WINDOWS_1251,
			          error );
			break;

		case 11:
			result = ( libpff_file_is_corrupted(
			          NULL,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 12:
			result = libpff_file_get_number_of_unallocated_blocks(
			          context->file,
			          LIBPFF_UNALLOCATED_BLOCK_TYPE_DATA,
			          NULL,
			          error );
			break;

		case 13:
			result = libpff_file_get_number_of_unallocated_blocks(
			          NULL,
			          LIBPFF_UNALLOCATED_BLOCK_TYPE_DATA,
			          &( context->value_int ),
			          error );
			break;

		case 14:
			result = libpff_file_get_unallocated_block(
			          context->file,
			          LIBPFF_UNALLOCATED_BLOCK_TYPE_DATA,
			          0,
			          NULL,
			          &( context->size64 ),
			          error );
			break;

		case 15:
			result = libpff_file_get_unallocated_block(
			          context->file,
			          LIBPFF_UNALLOCATED_BLOCK_TYPE_DATA,
			          0,
			          &( context->offset ),
			          NULL,
			          error );
			break;

		case 16:
			result = libpff_file_get_unallocated_block(
			          NULL,
			          LIBPFF_UNALLOCATED_BLOCK_TYPE_DATA,
			          0,
			          &( context->offset ),
			          &( context->size64 ),
			          error );
			break;

		case 17:
			result = libpff_file_get_unallocated_block(
			          context->file,
			          LIBPFF_UNALLOCATED_BLOCK_TYPE_DATA,
			          -1,
			          &( context->offset ),
			          &( context->size64 ),
			          error );
			break;

		case 18:
			result = libpff_file_recover_items(
			          NULL,
			          0,
			          error );
			break;

		case 19:
			result = libpff_file_get_number_of_recovered_items(
			          context->file,
			          NULL,
			          error );
			break;

		case 20:
			result = libpff_file_get_number_of_recovered_items(
			          NULL,
			          &( context->value_int ),
			          error );
			break;

		case 21:
			result = libpff_file_get_number_of_orphan_items(
			          context->file,
			          NULL,
			          error );
			break;

		case 22:
			result = libpff_file_get_number_of_orphan_items(
			          NULL,
			          &( context->value_int ),
			          error );
			break;

		case 23:
			result = libpff_file_get_orphan_item_by_index(
			          context->file,
			          0,
			          NULL,
			          error );
			break;

		case 24:
			result = libpff_file_get_orphan_item_by_index(
			          NULL,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 25:
			result = libpff_file_get_orphan_item_by_index(
			          context->file,
			          -1,
			          &( context->sub_item ),
			          error );
			break;

		case 26:
			*is_set_twice = 1;

			result = libpff_file_get_orphan_item_by_index(
			          context->file,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 27:
			result = libpff_file_get_orphan_item(
			          context->file,
			          0,
			          NULL,
			          error );
			break;

		case 28:
			result = libpff_file_get_orphan_item(
			          NULL,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 29:
			result = libpff_file_get_orphan_item(
			          context->file,
			          -1,
			          &( context->sub_item ),
			          error );
			break;

		case 30:
			*is_set_twice = 1;

			result = libpff_file_get_orphan_item(
			          context->file,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 31:
			result = libpff_file_get_root_item(
			          context->file,
			          NULL,
			          error );
			break;

		case 32:
			result = libpff_file_get_root_item(
			          NULL,
			          &( context->sub_item ),
			          error );
			break;

		case 33:
			*is_set_twice = 1;

			result = libpff_file_get_root_item(
			          context->file,
			          &( context->sub_item ),
			          error );
			break;

		case 34:
			result = libpff_file_get_message_store(
			          context->file,
			          NULL,
			          error );
			break;

		case 35:
			result = libpff_file_get_message_store(
			          NULL,
			          &( context->sub_item ),
			          error );
			break;

		case 36:
			*is_set_twice = 1;

			result = libpff_file_get_message_store(
			          context->file,
			          &( context->sub_item ),
			          error );
			break;

		case 37:
			result = libpff_file_get_name_to_id_map(
			          context->file,
			          NULL,
			          error );
			break;

		case 38:
			result = libpff_file_get_name_to_id_map(
			          NULL,
			          &( context->sub_item ),
			          error );
			break;

		case 39:
			*is_set_twice = 1;

			result = libpff_file_get_name_to_id_map(
			          context->file,
			          &( context->sub_item ),
			          error );
			break;

		case 40:
			result = libpff_file_get_root_folder(
			          context->file,
			          NULL,
			          error );
			break;

		case 41:
			result = libpff_file_get_root_folder(
			          NULL,
			          &( context->sub_item ),
			          error );
			break;

		case 42:
			*is_set_twice = 1;

			result = libpff_file_get_root_folder(
			          context->file,
			          &( context->sub_item ),
			          error );
			break;

		case 43:
			result = libpff_file_get_item_by_identifier(
			          context->file,
			          PFF_TEST_IMAGE_IDENTIFIER_FIRST_MESSAGE,
			          NULL,
			          error );
			break;

		case 44:
			result = libpff_file_get_item_by_identifier(
			          NULL,
			          PFF_TEST_IMAGE_IDENTIFIER_FIRST_MESSAGE,
			          &( context->sub_item ),
			          error );
			break;

		case 45:
			*is_set_twice = 1;

			result = libpff_file_get_item_by_identifier(
			          context->file,
			          PFF_TEST_IMAGE_IDENTIFIER_FIRST_MESSAGE,
			          &( context->sub_item ),
			          error );
			break;

		case 46:
			result = libpff_file_signal_abort(
			          NULL,
			          error );
			break;

		case 47:
			result = libpff_item_get_identifier(
			          context->item,
			          NULL,
			          error );
			break;

		case 48:
			result = libpff_item_get_identifier(
			          NULL,
			          &( context->value_32bit ),
			          error );
			break;

		case 49:
			result = libpff_item_get_number_of_record_sets(
			          context->item,
			          NULL,
			          error );
			break;

		case 50:
			result = libpff_item_get_number_of_record_sets(
			          NULL,
			          &( context->value_int ),
			          error );
			break;

		case 51:
			result = libpff_item_get_record_set_by_index(
			          context->item,
			          0,
			          NULL,
			          error );
			break;

		case 52:
			result = libpff_item_get_record_set_by_index(
			          NULL,
			          0,
			          &( context->record_set ),
			          error );
			break;

		case 53:
			result = libpff_item_get_record_set_by_index(
			          context->item,
			          -1,
			          &( context->record_set ),
			          error );
			break;

		case 54:
			*is_set_twice = 1;

			result = libpff_item_get_record_set_by_index(
			          context->item,
			          0,
			          &( context->record_set ),
			          error );
			break;

		case 55:
			result = libpff_item_get_number_of_entries(
			          context->item,
			          NULL,
			          error );
			break;

		case 56:
			result = libpff_item_get_number_of_entries(
			          NULL,
			          &( context->value_32bit ),
			          error );
			break;

		case 57:
			result = libpff_item_get_type(
			          context->item,
			          NULL,
			          error );
			break;

		case 58:
			result = libpff_item_get_type(
			          NULL,
			          &( context->value_8bit ),
			          error );
			break;

		case 59:
			result = libpff_item_get_number_of_sub_items(
			          context->item,
			          NULL,
			          error );
			break;

		case 60:
			result = libpff_item_get_number_of_sub_items(
			          NULL,
			          &( context->value_int ),
			          error );
			break;

		case 61:
			result = libpff_item_get_sub_item(
			          context->item,
			          0,
			          NULL,
			          error );
			break;

		case 62:
			result = libpff_item_get_sub_item(
			          NULL,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 63:
			result = libpff_item_get_sub_item(
			          context->item,
			          -1,
			          &( context->sub_item ),
			          error );
			break;

		case 64:
			*is_set_twice = 1;

			result = libpff_item_get_sub_item(
			          context->item,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 65:
			result = libpff_item_get_sub_item_by_identifier(
			          context->item,
			          PFF_TEST_IMAGE_IDENTIFIER_SUBTREE_FOLDER,
			          NULL,
			          error );
			break;

		case 66:
			result = libpff_item_get_sub_item_by_identifier(
			          NULL,
			          PFF_TEST_IMAGE_IDENTIFIER_SUBTREE_FOLDER,
			          &( context->sub_item ),
			          error );
			break;

		case 67:
			*is_set_twice = 1;

			result = libpff_item_get_sub_item_by_identifier(
			          context->item,
			          PFF_TEST_IMAGE_IDENTIFIER_SUBTREE_FOLDER,
			          &( context->sub_item ),
			          error );
			break;

		case 68:
			result = libpff_folder_get_type(
			          context->item,
			          NULL,
			          error );
			break;

		case 69:
			result = libpff_folder_get_type(
			          NULL,
			          &( context->value_8bit ),
			          error );
			break;

		case 70:
			result = libpff_folder_get_utf8_name_size(
			          context->item,
			          NULL,
			          error );
			break;

		case 71:
			result = libpff_folder_get_utf8_name_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 72:
			result = libpff_folder_get_utf8_name(
			          context->item,
			          NULL,
			          128,
			          error );
			break;

		case 73:
			result = libpff_folder_get_utf8_name(
			          context->item,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 74:
			result = libpff_folder_get_utf8_name(
			          NULL,
			          context->data,
			          128,
			          error );
			break;

		case 75:
			result = libpff_folder_get_utf16_name_size(
			          context->item,
			          NULL,
			          error );
			break;

		case 76:
			result = libpff_folder_get_utf16_name_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 77:
			result = libpff_folder_get_utf16_name(
			          context->item,
			          NULL,
			          64,
			          error );
			break;

		case 78:
			result = libpff_folder_get_utf16_name(
			          context->item,
			          context->utf16_data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 79:
			result = libpff_folder_get_utf16_name(
			          NULL,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 80:
			result = libpff_folder_get_number_of_sub_folders(
			          context->item,
			          NULL,
			          error );
			break;

		case 81:
			result = libpff_folder_get_number_of_sub_folders(
			          NULL,
			          &( context->value_int ),
			          error );
			break;

		case 82:
			result = libpff_folder_get_sub_folders(
			          context->item,
			          NULL,
			          error );
			break;

		case 83:
			result = libpff_folder_get_sub_folders(
			          NULL,
			          &( context->sub_item ),
			          error );
			break;

		case 84:
			*is_set_twice = 1;

			result = libpff_folder_get_sub_folders(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 85:
			result = libpff_folder_get_number_of_sub_messages(
			          context->item,
			          NULL,
			          error );
			break;

		case 86:
			result = libpff_folder_get_number_of_sub_messages(
			          NULL,
			          &( context->value_int ),
			          error );
			break;

		case 87:
			result = libpff_folder_get_sub_messages(
			          context->item,
			          NULL,
			          error );
			break;

		case 88:
			result = libpff_folder_get_sub_messages(
			          NULL,
			          &( context->sub_item ),
			          error );
			break;

		case 89:
			*is_set_twice = 1;

			result = libpff_folder_get_sub_messages(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 90:
			result = libpff_folder_get_number_of_sub_associated_contents(
			          context->item,
			          NULL,
			          error );
			break;

		case 91:
			result = libpff_folder_get_number_of_sub_associated_contents(
			          NULL,
			          &( context->value_int ),
			          error );
			break;

		case 92:
			result = libpff_folder_get_sub_associated_contents(
			          context->item,
			          NULL,
			          error );
			break;

		case 93:
			result = libpff_folder_get_sub_associated_contents(
			          NULL,
			          &( context->sub_item ),
			          error );
			break;

		case 94:
			*is_set_twice = 1;

			result = libpff_folder_get_sub_associated_contents(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 95:
			result = libpff_folder_get_unknowns(
			          context->item,
			          NULL,
			          error );
			break;

		case 96:
			result = libpff_folder_get_unknowns(
			          NULL,
			          &( context->sub_item ),
			          error );
			break;

		case 97:
			*is_set_twice = 1;

			result = libpff_folder_get_unknowns(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 98:
			result = libpff_folder_get_sub_folder(
			          context->item,
			          0,
			          NULL,
			          error );
			break;

		case 99:
			result = libpff_folder_get_sub_folder(
			          NULL,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 100:
			result = libpff_folder_get_sub_folder(
			          context->item,
			          -1,
			          &( context->sub_item ),
			          error );
			break;

		case 101:
			*is_set_twice = 1;

			result = libpff_folder_get_sub_folder(
			          context->item,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 102:
			result = libpff_folder_get_sub_folder_by_utf8_name(
			          context->item,
			          NULL,
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 103:
			result = libpff_folder_get_sub_folder_by_utf8_name(
			          context->item,
			          (uint8_t *) "Inbox",
			          5,
			          NULL,
			          error );
			break;

		case 104:
			result = libpff_folder_get_sub_folder_by_utf8_name(
			          NULL,
			          (uint8_t *) "Inbox",
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 105:
			*is_set_twice = 1;

			result = libpff_folder_get_sub_folder_by_utf8_name(
			          context->item,
			          (uint8_t *) "Inbox",
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 106:
			result = libpff_folder_get_sub_folder_by_utf16_name(
			          context->item,
			          NULL,
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 107:
			result = libpff_folder_get_sub_folder_by_utf16_name(
			          context->item,
			          utf16_inbox,
			          5,
			          NULL,
			          error );
			break;

		case 108:
			result = libpff_folder_get_sub_folder_by_utf16_name(
			          NULL,
			          utf16_inbox,
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 109:
			*is_set_twice = 1;

			result = libpff_folder_get_sub_folder_by_utf16_name(
			          context->item,
			          utf16_inbox,
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 110:
			result = libpff_folder_get_sub_message(
			          context->item,
			          0,
			          NULL,
			          error );
			break;

		case 111:
			result = libpff_folder_get_sub_message(
			          NULL,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 112:
			result = libpff_folder_get_sub_message(
			          context->item,
			          -1,
			          &( context->sub_item ),
			          error );
			break;

		case 113:
			*is_set_twice = 1;

			result = libpff_folder_get_sub_message(
			          context->item,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 114:
			result = libpff_folder_get_sub_message_by_utf8_name(
			          context->item,
			          NULL,
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 115:
			result = libpff_folder_get_sub_message_by_utf8_name(
			          context->item,
			          (uint8_t *) "plain",
			          5,
			          NULL,
			          error );
			break;

		case 116:
			result = libpff_folder_get_sub_message_by_utf8_name(
			          NULL,
			          (uint8_t *) "plain",
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 117:
			*is_set_twice = 1;

			result = libpff_folder_get_sub_message_by_utf8_name(
			          context->item,
			          (uint8_t *) "plain",
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 118:
			result = libpff_folder_get_sub_message_by_utf16_name(
			          context->item,
			          NULL,
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 119:
			result = libpff_folder_get_sub_message_by_utf16_name(
			          context->item,
			          utf16_plain,
			          5,
			          NULL,
			          error );
			break;

		case 120:
			result = libpff_folder_get_sub_message_by_utf16_name(
			          NULL,
			          utf16_plain,
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 121:
			*is_set_twice = 1;

			result = libpff_folder_get_sub_message_by_utf16_name(
			          context->item,
			          utf16_plain,
			          5,
			          &( context->sub_item ),
			          error );
			break;

		case 122:
			result = libpff_folder_get_sub_associated_content(
			          context->item,
			          0,
			          NULL,
			          error );
			break;

		case 123:
			result = libpff_folder_get_sub_associated_content(
			          NULL,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 124:
			result = libpff_folder_get_sub_associated_content(
			          context->item,
			          -1,
			          &( context->sub_item ),
			          error );
			break;

		case 125:
			*is_set_twice = 1;

			result = libpff_folder_get_sub_associated_content(
			          context->item,
			          0,
			          &( context->sub_item ),
			          error );
			break;

		case 126:
			result = libpff_message_get_entry_value_utf8_string_size(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          NULL,
			          error );
			break;

		case 127:
			result = libpff_message_get_entry_value_utf8_string_size(
			          NULL,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          &( context->size ),
			          error );
			break;

		case 128:
			result = libpff_message_get_entry_value_utf8_string(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          NULL,
			          128,
			          error );
			break;

		case 129:
			result = libpff_message_get_entry_value_utf8_string(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 130:
			result = libpff_message_get_entry_value_utf8_string(
			          NULL,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          context->data,
			          128,
			          error );
			break;

		case 131:
			result = libpff_message_get_entry_value_utf16_string_size(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          NULL,
			          error );
			break;

		case 132:
			result = libpff_message_get_entry_value_utf16_string_size(
			          NULL,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          &( context->size ),
			          error );
			break;

		case 133:
			result = libpff_message_get_entry_value_utf16_string(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          NULL,
			          64,
			          error );
			break;

		case 134:
			result = libpff_message_get_entry_value_utf16_string(
			          context->item,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          context->utf16_data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 135:
			result = libpff_message_get_entry_value_utf16_string(
			          NULL,
			          LIBPFF_ENTRY_TYPE_MESSAGE_SUBJECT,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 136:
			result = libpff_message_get_client_submit_time(
			          context->item,
			          NULL,
			          error );
			break;

		case 137:
			result = libpff_message_get_client_submit_time(
			          NULL,
			          &( context->value_64bit ),
			          error );
			break;

		case 138:
			result = libpff_message_get_delivery_time(
			          context->item,
			          NULL,
			          error );
			break;

		case 139:
			result = libpff_message_get_delivery_time(
			          NULL,
			          &( context->value_64bit ),
			          error );
			break;

		case 140:
			result = libpff_message_get_creation_time(
			          context->item,
			          NULL,
			          error );
			break;

		case 141:
			result = libpff_message_get_creation_time(
			          NULL,
			          &( context->value_64bit ),
			          error );
			break;

		case 142:
			result = libpff_message_get_modification_time(
			          context->item,
			          NULL,
			          error );
			break;

		case 143:
			result = libpff_message_get_modification_time(
			          NULL,
			          &( context->value_64bit ),
			          error );
			break;

		case 144:
			result = libpff_message_get_number_of_attachments(
			          context->item,
			          NULL,
			          error );
			break;

		case 145:
			result = libpff_message_get_number_of_attachments(
			          NULL,
			          &( context->value_int ),
			          error );
			break;

		case 146:
			result = libpff_message_get_recipients(
			          context->item,
			          NULL,
			          error );
			break;

		case 147:
			result = libpff_message_get_recipients(
			          NULL,
			          &( context->sub_item ),
			          error );
			break;

		case 148:
			*is_set_twice = 1;

			result = libpff_message_get_recipients(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 149:
			result = libpff_message_get_plain_text_body_size(
			          context->item,
			          NULL,
			          error );
			break;

		case 150:
			result = libpff_message_get_plain_text_body_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 151:
			result = libpff_message_get_plain_text_body(
			          context->item,
			          NULL,
			          128,
			          error );
			break;

		case 152:
			result = libpff_message_get_plain_text_body(
			          context->item,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 153:
			result = libpff_message_get_plain_text_body(
			          NULL,
			          context->data,
			          128,
			          error );
			break;

		case 154:
			result = libpff_message_get_html_body_size(
			          context->item,
			          NULL,
			          error );
			break;

		case 155:
			result = libpff_message_get_html_body_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 156:
			result = libpff_message_get_html_body(
			          context->item,
			          NULL,
			          128,
			          error );
			break;

		case 157:
			result = libpff_message_get_html_body(
			          NULL,
			          context->data,
			          128,
			          error );
			break;

		case 158:
			result = libpff_message_get_rtf_body_size(
			          context->item,
			          NULL,
			          error );
			break;

		case 159:
			result = libpff_message_get_rtf_body_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 160:
			result = libpff_message_get_rtf_body(
			          context->item,
			          NULL,
			          128,
			          error );
			break;

		case 161:
			result = libpff_message_get_rtf_body(
			          NULL,
			          context->data,
			          128,
			          error );
			break;

		case 162:
			result = libpff_message_get_attachment(
			          context->item,
			          1,
			          NULL,
			          error );
			break;

		case 163:
			result = libpff_message_get_attachment(
			          NULL,
			          1,
			          &( context->sub_item ),
			          error );
			break;

		case 164:
			result = libpff_message_get_attachment(
			          context->item,
			          -1,
			          &( context->sub_item ),
			          error );
			break;

		case 165:
			*is_set_twice = 1;

			result = libpff_message_get_attachment(
			          context->item,
			          1,
			          &( context->sub_item ),
			          error );
			break;

		case 166:
			result = libpff_message_get_attachments(
			          context->item,
			          NULL,
			          error );
			break;

		case 167:
			result = libpff_message_get_attachments(
			          NULL,
			          &( context->sub_item ),
			          error );
			break;

		case 168:
			*is_set_twice = 1;

			result = libpff_message_get_attachments(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 169:
			result = libpff_attachment_get_type(
			          context->item,
			          NULL,
			          error );
			break;

		case 170:
			result = libpff_attachment_get_type(
			          NULL,
			          &( context->value_int ),
			          error );
			break;

		case 171:
			result = libpff_attachment_get_data_size(
			          context->item,
			          NULL,
			          error );
			break;

		case 172:
			result = libpff_attachment_get_data_size(
			          NULL,
			          &( context->size64 ),
			          error );
			break;

		case 173:
			result = ( libpff_attachment_data_read_buffer(
			          context->item,
			          NULL,
			          128,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 174:
			result = ( libpff_attachment_data_read_buffer(
			          context->item,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 175:
			result = ( libpff_attachment_data_read_buffer(
			          NULL,
			          context->data,
			          128,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 176:
			result = ( libpff_attachment_data_seek_offset(
			          NULL,
			          1,
			          SEEK_SET,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 177:
			result = libpff_attachment_get_data_file_io_handle(
			          context->item,
			          NULL,
			          error );
			break;

		case 178:
			result = libpff_attachment_get_data_file_io_handle(
			          NULL,
			          &( context->data_file_io_handle ),
			          error );
			break;

		case 179:
			*is_set_twice = 1;

			result = libpff_attachment_get_data_file_io_handle(
			          context->item,
			          &( context->data_file_io_handle ),
			          error );
			break;

		case 180:
			result = libpff_attachment_get_item(
			          context->item,
			          NULL,
			          error );
			break;

		case 181:
			result = libpff_attachment_get_item(
			          NULL,
			          &( context->sub_item ),
			          error );
			break;

		case 182:
			*is_set_twice = 1;

			result = libpff_attachment_get_item(
			          context->item,
			          &( context->sub_item ),
			          error );
			break;

		case 183:
			result = libpff_item_get_value_type(
			          context->item,
			          0,
			          0x0037,
			          NULL,
			          0,
			          error );
			break;

		case 184:
			result = libpff_item_get_value_type(
			          NULL,
			          0,
			          0x0037,
			          &( context->value_32bit ),
			          0,
			          error );
			break;

		case 185:
			result = libpff_item_get_entry_value(
			          context->item,
			          0,
			          0x0037,
			          NULL,
			          &( context->value_data ),
			          &( context->size ),
			          0,
			          error );
			break;

		case 186:
			result = libpff_item_get_entry_value(
			          context->item,
			          0,
			          0x0037,
			          &( context->value_32bit ),
			          NULL,
			          &( context->size ),
			          0,
			          error );
			break;

		case 187:
			result = libpff_item_get_entry_value(
			          context->item,
			          0,
			          0x0037,
			          &( context->value_32bit ),
			          &( context->value_data ),
			          NULL,
			          0,
			          error );
			break;

		case 188:
			result = libpff_item_get_entry_value(
			          NULL,
			          0,
			          0x0037,
			          &( context->value_32bit ),
			          &( context->value_data ),
			          &( context->size ),
			          0,
			          error );
			break;

		case 189:
			result = libpff_item_get_entry_value_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_32bit ),
			          &( context->value_data ),
			          &( context->size ),
			          error );
			break;

		case 190:
			result = libpff_item_get_entry_value_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_32bit ),
			          &( context->value_data ),
			          &( context->size ),
			          error );
			break;

		case 191:
			result = libpff_item_get_entry_value_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_32bit ),
			          &( context->value_data ),
			          &( context->size ),
			          error );
			break;

		case 192:
			result = libpff_item_get_entry_value_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_32bit ),
			          &( context->value_data ),
			          &( context->size ),
			          error );
			break;

		case 193:
			result = libpff_item_get_entry_value_boolean(
			          context->item,
			          0,
			          0x6010,
			          NULL,
			          0,
			          error );
			break;

		case 194:
			result = libpff_item_get_entry_value_boolean(
			          NULL,
			          0,
			          0x6010,
			          &( context->value_8bit ),
			          0,
			          error );
			break;

		case 195:
			result = libpff_item_get_entry_value_boolean_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_8bit ),
			          error );
			break;

		case 196:
			result = libpff_item_get_entry_value_boolean_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_8bit ),
			          error );
			break;

		case 197:
			result = libpff_item_get_entry_value_boolean_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_8bit ),
			          error );
			break;

		case 198:
			result = libpff_item_get_entry_value_boolean_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_8bit ),
			          error );
			break;

		case 199:
			result = libpff_item_get_entry_value_16bit(
			          context->item,
			          0,
			          0x6000,
			          NULL,
			          0,
			          error );
			break;

		case 200:
			result = libpff_item_get_entry_value_16bit(
			          NULL,
			          0,
			          0x6000,
			          &( context->value_16bit ),
			          0,
			          error );
			break;

		case 201:
			result = libpff_item_get_entry_value_16bit_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_16bit ),
			          error );
			break;

		case 202:
			result = libpff_item_get_entry_value_16bit_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_16bit ),
			          error );
			break;

		case 203:
			result = libpff_item_get_entry_value_16bit_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_16bit ),
			          error );
			break;

		case 204:
			result = libpff_item_get_entry_value_16bit_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_16bit ),
			          error );
			break;

		case 205:
			result = libpff_item_get_entry_value_32bit(
			          context->item,
			          0,
			          0x0017,
			          NULL,
			          0,
			          error );
			break;

		case 206:
			result = libpff_item_get_entry_value_32bit(
			          NULL,
			          0,
			          0x0017,
			          &( context->value_32bit ),
			          0,
			          error );
			break;

		case 207:
			result = libpff_item_get_entry_value_32bit_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_32bit ),
			          error );
			break;

		case 208:
			result = libpff_item_get_entry_value_32bit_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_32bit ),
			          error );
			break;

		case 209:
			result = libpff_item_get_entry_value_32bit_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_32bit ),
			          error );
			break;

		case 210:
			result = libpff_item_get_entry_value_32bit_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_32bit ),
			          error );
			break;

		case 211:
			result = libpff_item_get_entry_value_64bit(
			          context->item,
			          0,
			          0x6001,
			          NULL,
			          0,
			          error );
			break;

		case 212:
			result = libpff_item_get_entry_value_64bit(
			          NULL,
			          0,
			          0x6001,
			          &( context->value_64bit ),
			          0,
			          error );
			break;

		case 213:
			result = libpff_item_get_entry_value_64bit_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_64bit ),
			          error );
			break;

		case 214:
			result = libpff_item_get_entry_value_64bit_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_64bit ),
			          error );
			break;

		case 215:
			result = libpff_item_get_entry_value_64bit_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_64bit ),
			          error );
			break;

		case 216:
			result = libpff_item_get_entry_value_64bit_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_64bit ),
			          error );
			break;

		case 217:
			result = libpff_item_get_entry_value_filetime(
			          context->item,
			          0,
			          0x0039,
			          NULL,
			          0,
			          error );
			break;

		case 218:
			result = libpff_item_get_entry_value_filetime(
			          NULL,
			          0,
			          0x0039,
			          &( context->value_64bit ),
			          0,
			          error );
			break;

		case 219:
			result = libpff_item_get_entry_value_filetime_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_64bit ),
			          error );
			break;

		case 220:
			result = libpff_item_get_entry_value_filetime_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_64bit ),
			          error );
			break;

		case 221:
			result = libpff_item_get_entry_value_filetime_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_64bit ),
			          error );
			break;

		case 222:
			result = libpff_item_get_entry_value_filetime_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_64bit ),
			          error );
			break;

		case 223:
			result = libpff_item_get_entry_value_size(
			          context->item,
			          0,
			          0x0e08,
			          NULL,
			          0,
			          error );
			break;

		case 224:
			result = libpff_item_get_entry_value_size(
			          NULL,
			          0,
			          0x0e08,
			          &( context->size ),
			          0,
			          error );
			break;

		case 225:
			result = libpff_item_get_entry_value_size_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->size ),
			          error );
			break;

		case 226:
			result = libpff_item_get_entry_value_size_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->size ),
			          error );
			break;

		case 227:
			result = libpff_item_get_entry_value_size_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->size ),
			          error );
			break;

		case 228:
			result = libpff_item_get_entry_value_size_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          &( context->size ),
			          error );
			break;

		case 229:
			result = libpff_item_get_entry_value_floating_point(
			          context->item,
			          0,
			          0x6002,
			          NULL,
			          0,
			          error );
			break;

		case 230:
			result = libpff_item_get_entry_value_floating_point(
			          NULL,
			          0,
			          0x6002,
			          &( context->value_double ),
			          0,
			          error );
			break;

		case 231:
			result = libpff_item_get_entry_value_floating_point_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_double ),
			          error );
			break;

		case 232:
			result = libpff_item_get_entry_value_floating_point_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->value_double ),
			          error );
			break;

		case 233:
			result = libpff_item_get_entry_value_floating_point_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->value_double ),
			          error );
			break;

		case 234:
			result = libpff_item_get_entry_value_floating_point_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          &( context->value_double ),
			          error );
			break;

		case 235:
			result = libpff_item_get_entry_value_utf8_string_size(
			          context->item,
			          0,
			          0x0037,
			          NULL,
			          0,
			          error );
			break;

		case 236:
			result = libpff_item_get_entry_value_utf8_string_size(
			          NULL,
			          0,
			          0x0037,
			          &( context->size ),
			          0,
			          error );
			break;

		case 237:
			result = libpff_item_get_entry_value_utf8_string_size_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->size ),
			          error );
			break;

		case 238:
			result = libpff_item_get_entry_value_utf8_string_size_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->size ),
			          error );
			break;

		case 239:
			result = libpff_item_get_entry_value_utf8_string_size_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->size ),
			          error );
			break;

		case 240:
			result = libpff_item_get_entry_value_utf8_string_size_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          &( context->size ),
			          error );
			break;

		case 241:
			result = libpff_item_get_entry_value_utf8_string(
			          context->item,
			          0,
			          0x0037,
			          NULL,
			          128,
			          0,
			          error );
			break;

		case 242:
			result = libpff_item_get_entry_value_utf8_string(
			          context->item,
			          0,
			          0x0037,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          0,
			          error );
			break;

		case 243:
			result = libpff_item_get_entry_value_utf8_string(
			          NULL,
			          0,
			          0x0037,
			          context->data,
			          128,
			          0,
			          error );
			break;

		case 244:
			result = libpff_item_get_entry_value_utf8_string_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          context->data,
			          128,
			          error );
			break;

		case 245:
			result = libpff_item_get_entry_value_utf8_string_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          context->data,
			          128,
			          error );
			break;

		case 246:
			result = libpff_item_get_entry_value_utf8_string_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          context->data,
			          128,
			          error );
			break;

		case 247:
			result = libpff_item_get_entry_value_utf8_string_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          context->data,
			          128,
			          error );
			break;

		case 248:
			result = libpff_item_get_entry_value_utf16_string_size(
			          context->item,
			          0,
			          0x0037,
			          NULL,
			          0,
			          error );
			break;

		case 249:
			result = libpff_item_get_entry_value_utf16_string_size(
			          NULL,
			          0,
			          0x0037,
			          &( context->size ),
			          0,
			          error );
			break;

		case 250:
			result = libpff_item_get_entry_value_utf16_string_size_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->size ),
			          error );
			break;

		case 251:
			result = libpff_item_get_entry_value_utf16_string_size_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->size ),
			          error );
			break;

		case 252:
			result = libpff_item_get_entry_value_utf16_string_size_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->size ),
			          error );
			break;

		case 253:
			result = libpff_item_get_entry_value_utf16_string_size_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          &( context->size ),
			          error );
			break;

		case 254:
			result = libpff_item_get_entry_value_utf16_string(
			          context->item,
			          0,
			          0x0037,
			          NULL,
			          64,
			          0,
			          error );
			break;

		case 255:
			result = libpff_item_get_entry_value_utf16_string(
			          context->item,
			          0,
			          0x0037,
			          context->utf16_data,
			          (size_t) SSIZE_MAX + 1,
			          0,
			          error );
			break;

		case 256:
			result = libpff_item_get_entry_value_utf16_string(
			          NULL,
			          0,
			          0x0037,
			          context->utf16_data,
			          64,
			          0,
			          error );
			break;

		case 257:
			result = libpff_item_get_entry_value_utf16_string_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 258:
			result = libpff_item_get_entry_value_utf16_string_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 259:
			result = libpff_item_get_entry_value_utf16_string_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 260:
			result = libpff_item_get_entry_value_utf16_string_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 261:
			result = libpff_item_get_entry_value_binary_data_size(
			          context->item,
			          0,
			          0x0071,
			          NULL,
			          0,
			          error );
			break;

		case 262:
			result = libpff_item_get_entry_value_binary_data_size(
			          NULL,
			          0,
			          0x0071,
			          &( context->size ),
			          0,
			          error );
			break;

		case 263:
			result = libpff_item_get_entry_value_binary_data_size_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->size ),
			          error );
			break;

		case 264:
			result = libpff_item_get_entry_value_binary_data_size_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          &( context->size ),
			          error );
			break;

		case 265:
			result = libpff_item_get_entry_value_binary_data_size_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          &( context->size ),
			          error );
			break;

		case 266:
			result = libpff_item_get_entry_value_binary_data_size_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          &( context->size ),
			          error );
			break;

		case 267:
			result = libpff_item_get_entry_value_binary_data(
			          context->item,
			          0,
			          0x0071,
			          NULL,
			          128,
			          0,
			          error );
			break;

		case 268:
			result = libpff_item_get_entry_value_binary_data(
			          context->item,
			          0,
			          0x0071,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          0,
			          error );
			break;

		case 269:
			result = libpff_item_get_entry_value_binary_data(
			          NULL,
			          0,
			          0x0071,
			          context->data,
			          128,
			          0,
			          error );
			break;

		case 270:
			result = libpff_item_get_entry_value_binary_data_by_utf8_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          context->data,
			          128,
			          error );
			break;

		case 271:
			result = libpff_item_get_entry_value_binary_data_by_utf8_name(
			          NULL,
			          0,
			          (uint8_t *) "Keywords",
			          8,
			          context->data,
			          128,
			          error );
			break;

		case 272:
			result = libpff_item_get_entry_value_binary_data_by_utf16_name(
			          context->item,
			          0,
			          NULL,
			          8,
			          context->data,
			          128,
			          error );
			break;

		case 273:
			result = libpff_item_get_entry_value_binary_data_by_utf16_name(
			          NULL,
			          0,
			          utf16_keywords,
			          8,
			          context->data,
			          128,
			          error );
			break;

		case 274:
			result = libpff_item_get_entry_value_guid(
			          context->item,
			          0,
			          0x6007,
			          NULL,
			          16,
			          0,
			          error );
			break;

		case 275:
			result = libpff_item_get_entry_value_guid(
			          NULL,
			          0,
			          0x6007,
			          context->data,
			          16,
			          0,
			          error );
			break;

		case 276:
			result = libpff_item_get_entry_multi_value(
			          context->item,
			          0,
			          0x6009,
			          NULL,
			          0,
			          error );
			break;

		case 277:
			result = libpff_item_get_entry_multi_value(
			          NULL,
			          0,
			          0x6009,
			          &( context->multi_value ),
			          0,
			          error );
			break;

		case 278:
			*is_set_twice = 1;

			result = libpff_item_get_entry_multi_value(
			          context->item,
			          0,
			          0x6009,
			          &( context->multi_value ),
			          0,
			          error );
			break;

		case 279:
			result = libpff_item_get_number_of_sets(
			          context->item,
			          NULL,
			          error );
			break;

		case 280:
			result = libpff_item_get_number_of_sets(
			          NULL,
			          &( context->value_32bit ),
			          error );
			break;

		case 281:
			result = libpff_item_get_entry_type(
			          context->item,
			          0,
			          1,
			          NULL,
			          &( context->value_32bit2 ),
			          &( context->name_to_id_map_entry ),
			          error );
			break;

		case 282:
			result = libpff_item_get_entry_type(
			          context->item,
			          0,
			          1,
			          &( context->value_32bit ),
			          NULL,
			          &( context->name_to_id_map_entry ),
			          error );
			break;

		case 283:
			result = libpff_item_get_entry_type(
			          context->item,
			          0,
			          1,
			          &( context->value_32bit ),
			          &( context->value_32bit2 ),
			          NULL,
			          error );
			break;

		case 284:
			result = libpff_item_get_entry_type(
			          NULL,
			          0,
			          1,
			          &( context->value_32bit ),
			          &( context->value_32bit2 ),
			          &( context->name_to_id_map_entry ),
			          error );
			break;

		case 285:
			result = libpff_item_clone(
			          NULL,
			          context->item,
			          error );
			break;

		case 286:
			*is_set_twice = 1;

			result = libpff_item_clone(
			          &( context->sub_item ),
			          context->item,
			          error );
			break;

		case 287:
			result = libpff_record_set_get_number_of_entries(
			          context->record_set,
			          NULL,
			          error );
			break;

		case 288:
			result = libpff_record_set_get_number_of_entries(
			          NULL,
			          &( context->value_int ),
			          error );
			break;

		case 289:
			result = libpff_record_set_get_entry_by_index(
			          context->record_set,
			          0,
			          NULL,
			          error );
			break;

		case 290:
			result = libpff_record_set_get_entry_by_index(
			          NULL,
			          0,
			          &( context->record_entry ),
			          error );
			break;

		case 291:
			result = libpff_record_set_get_entry_by_index(
			          context->record_set,
			          -1,
			          &( context->record_entry ),
			          error );
			break;

		case 292:
			result = libpff_record_set_get_entry_by_type(
			          context->record_set,
			          0x8554,
			          0,
			          NULL,
			          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
			          error );
			break;

		case 293:
			result = libpff_record_set_get_entry_by_type(
			          NULL,
			          0x8554,
			          0,
			          &( context->record_entry ),
			          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
			          error );
			break;

		case 294:
			result = libpff_record_set_get_entry_by_utf8_name(
			          context->record_set,
			          NULL,
			          8,
			          0,
			          &( context->record_entry ),
			          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
			          error );
			break;

		case 295:
			result = libpff_record_set_get_entry_by_utf8_name(
			          context->record_set,
			          (uint8_t *) "Keywords",
			          8,
			          0,
			          NULL,
			          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
			          error );
			break;

		case 296:
			result = libpff_record_set_get_entry_by_utf8_name(
			          NULL,
			          (uint8_t *) "Keywords",
			          8,
			          0,
			          &( context->record_entry ),
			          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
			          error );
			break;

		case 297:
			result = libpff_record_set_get_entry_by_utf16_name(
			          context->record_set,
			          NULL,
			          8,
			          0,
			          &( context->record_entry ),
			          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
			          error );
			break;

		case 298:
			result = libpff_record_set_get_entry_by_utf16_name(
			          context->record_set,
			          utf16_keywords,
			          8,
			          0,
			          NULL,
			          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
			          error );
			break;

		case 299:
			result = libpff_record_set_get_entry_by_utf16_name(
			          NULL,
			          utf16_keywords,
			          8,
			          0,
			          &( context->record_entry ),
			          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
			          error );
			break;

		case 300:
			result = libpff_record_entry_get_entry_type(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 301:
			result = libpff_record_entry_get_entry_type(
			          NULL,
			          &( context->value_32bit ),
			          error );
			break;

		case 302:
			result = libpff_record_entry_get_value_type(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 303:
			result = libpff_record_entry_get_value_type(
			          NULL,
			          &( context->value_32bit ),
			          error );
			break;

		case 304:
			result = libpff_record_entry_get_name_to_id_map_entry(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 305:
			result = libpff_record_entry_get_name_to_id_map_entry(
			          NULL,
			          &( context->name_to_id_map_entry ),
			          error );
			break;

		case 306:
			result = libpff_record_entry_get_data_size(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 307:
			result = libpff_record_entry_get_data_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 308:
			result = libpff_record_entry_get_data(
			          context->record_entry,
			          NULL,
			          128,
			          error );
			break;

		case 309:
			result = libpff_record_entry_get_data(
			          context->record_entry,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 310:
			result = libpff_record_entry_get_data(
			          NULL,
			          context->data,
			          128,
			          error );
			break;

		case 311:
			result = libpff_record_entry_get_data_as_boolean(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 312:
			result = libpff_record_entry_get_data_as_boolean(
			          NULL,
			          &( context->value_8bit ),
			          error );
			break;

		case 313:
			result = libpff_record_entry_get_data_as_16bit_integer(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 314:
			result = libpff_record_entry_get_data_as_16bit_integer(
			          NULL,
			          &( context->value_16bit ),
			          error );
			break;

		case 315:
			result = libpff_record_entry_get_data_as_32bit_integer(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 316:
			result = libpff_record_entry_get_data_as_32bit_integer(
			          NULL,
			          &( context->value_32bit ),
			          error );
			break;

		case 317:
			result = libpff_record_entry_get_data_as_64bit_integer(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 318:
			result = libpff_record_entry_get_data_as_64bit_integer(
			          NULL,
			          &( context->value_64bit ),
			          error );
			break;

		case 319:
			result = libpff_record_entry_get_data_as_filetime(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 320:
			result = libpff_record_entry_get_data_as_filetime(
			          NULL,
			          &( context->value_64bit ),
			          error );
			break;

		case 321:
			result = libpff_record_entry_get_data_as_floatingtime(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 322:
			result = libpff_record_entry_get_data_as_floatingtime(
			          NULL,
			          &( context->value_64bit ),
			          error );
			break;

		case 323:
			result = libpff_record_entry_get_data_as_size(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 324:
			result = libpff_record_entry_get_data_as_size(
			          NULL,
			          &( context->size64 ),
			          error );
			break;

		case 325:
			result = libpff_record_entry_get_data_as_floating_point(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 326:
			result = libpff_record_entry_get_data_as_floating_point(
			          NULL,
			          &( context->value_double ),
			          error );
			break;

		case 327:
			result = libpff_record_entry_get_data_as_utf8_string_size(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 328:
			result = libpff_record_entry_get_data_as_utf8_string_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 329:
			result = libpff_record_entry_get_data_as_utf8_string(
			          context->record_entry,
			          NULL,
			          128,
			          error );
			break;

		case 330:
			result = libpff_record_entry_get_data_as_utf8_string(
			          context->record_entry,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 331:
			result = libpff_record_entry_get_data_as_utf8_string(
			          NULL,
			          context->data,
			          128,
			          error );
			break;

		case 332:
			result = libpff_record_entry_get_data_as_utf16_string_size(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 333:
			result = libpff_record_entry_get_data_as_utf16_string_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 334:
			result = libpff_record_entry_get_data_as_utf16_string(
			          context->record_entry,
			          NULL,
			          64,
			          error );
			break;

		case 335:
			result = libpff_record_entry_get_data_as_utf16_string(
			          context->record_entry,
			          context->utf16_data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 336:
			result = libpff_record_entry_get_data_as_utf16_string(
			          NULL,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 337:
			result = libpff_record_entry_get_data_as_guid(
			          context->record_entry,
			          NULL,
			          16,
			          error );
			break;

		case 338:
			result = libpff_record_entry_get_data_as_guid(
			          NULL,
			          context->data,
			          16,
			          error );
			break;

		case 339:
			result = libpff_record_entry_get_multi_value(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 340:
			result = libpff_record_entry_get_multi_value(
			          NULL,
			          &( context->multi_value ),
			          error );
			break;

		case 341:
			result = libpff_record_entry_get_multi_value(
			          context->record_entry,
			          &( context->multi_value ),
			          error );
			break;

		case 342:
			result = libpff_record_entry_get_value_data_size(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 343:
			result = libpff_record_entry_get_value_data_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 344:
			result = libpff_record_entry_copy_value_data(
			          context->record_entry,
			          NULL,
			          128,
			          error );
			break;

		case 345:
			result = libpff_record_entry_copy_value_data(
			          context->record_entry,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 346:
			result = libpff_record_entry_copy_value_data(
			          NULL,
			          context->data,
			          128,
			          error );
			break;

		case 347:
			result = libpff_record_entry_get_value_boolean(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 348:
			result = libpff_record_entry_get_value_boolean(
			          NULL,
			          &( context->value_8bit ),
			          error );
			break;

		case 349:
			result = libpff_record_entry_get_value_16bit(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 350:
			result = libpff_record_entry_get_value_16bit(
			          NULL,
			          &( context->value_16bit ),
			          error );
			break;

		case 351:
			result = libpff_record_entry_get_value_32bit(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 352:
			result = libpff_record_entry_get_value_32bit(
			          NULL,
			          &( context->value_32bit ),
			          error );
			break;

		case 353:
			result = libpff_record_entry_get_value_64bit(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 354:
			result = libpff_record_entry_get_value_64bit(
			          NULL,
			          &( context->value_64bit ),
			          error );
			break;

		case 355:
			result = libpff_record_entry_get_value_filetime(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 356:
			result = libpff_record_entry_get_value_filetime(
			          NULL,
			          &( context->value_64bit ),
			          error );
			break;

		case 357:
			result = libpff_record_entry_get_value_size(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 358:
			result = libpff_record_entry_get_value_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 359:
			result = libpff_record_entry_get_value_floating_point(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 360:
			result = libpff_record_entry_get_value_floating_point(
			          NULL,
			          &( context->value_double ),
			          error );
			break;

		case 361:
			result = libpff_record_entry_get_value_utf8_string_size(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 362:
			result = libpff_record_entry_get_value_utf8_string_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 363:
			result = libpff_record_entry_get_value_utf8_string(
			          context->record_entry,
			          NULL,
			          128,
			          error );
			break;

		case 364:
			result = libpff_record_entry_get_value_utf8_string(
			          context->record_entry,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 365:
			result = libpff_record_entry_get_value_utf8_string(
			          NULL,
			          context->data,
			          128,
			          error );
			break;

		case 366:
			result = libpff_record_entry_get_value_utf16_string_size(
			          context->record_entry,
			          NULL,
			          error );
			break;

		case 367:
			result = libpff_record_entry_get_value_utf16_string_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 368:
			result = libpff_record_entry_get_value_utf16_string(
			          context->record_entry,
			          NULL,
			          64,
			          error );
			break;

		case 369:
			result = libpff_record_entry_get_value_utf16_string(
			          context->record_entry,
			          context->utf16_data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 370:
			result = libpff_record_entry_get_value_utf16_string(
			          NULL,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 371:
			result = ( libpff_record_entry_read_buffer(
			          context->record_entry,
			          NULL,
			          128,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 372:
			result = ( libpff_record_entry_read_buffer(
			          context->record_entry,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 373:
			result = ( libpff_record_entry_read_buffer(
			          NULL,
			          context->data,
			          128,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 374:
			result = ( libpff_record_entry_seek_offset(
			          NULL,
			          1,
			          SEEK_SET,
			          error ) == -1 ) ? -1 : 1;
			break;

		case 375:
			result = libpff_multi_value_get_number_of_values(
			          context->multi_value,
			          NULL,
			          error );
			break;

		case 376:
			result = libpff_multi_value_get_number_of_values(
			          NULL,
			          &( context->value_int ),
			          error );
			break;

		case 377:
			result = libpff_multi_value_get_value(
			          context->multi_value,
			          1,
			          NULL,
			          &( context->value_data ),
			          &( context->size ),
			          error );
			break;

		case 378:
			result = libpff_multi_value_get_value(
			          context->multi_value,
			          1,
			          &( context->value_32bit ),
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 379:
			result = libpff_multi_value_get_value(
			          context->multi_value,
			          1,
			          &( context->value_32bit ),
			          &( context->value_data ),
			          NULL,
			          error );
			break;

		case 380:
			result = libpff_multi_value_get_value(
			          NULL,
			          1,
			          &( context->value_32bit ),
			          &( context->value_data ),
			          &( context->size ),
			          error );
			break;

		case 381:
			result = libpff_multi_value_get_value_32bit(
			          context->multi_value,
			          1,
			          NULL,
			          error );
			break;

		case 382:
			result = libpff_multi_value_get_value_32bit(
			          NULL,
			          1,
			          &( context->value_32bit ),
			          error );
			break;

		case 383:
			result = libpff_multi_value_get_value_64bit(
			          context->multi_value,
			          1,
			          NULL,
			          error );
			break;

		case 384:
			result = libpff_multi_value_get_value_64bit(
			          NULL,
			          1,
			          &( context->value_64bit ),
			          error );
			break;

		case 385:
			result = libpff_multi_value_get_value_filetime(
			          context->multi_value,
			          1,
			          NULL,
			          error );
			break;

		case 386:
			result = libpff_multi_value_get_value_filetime(
			          NULL,
			          1,
			          &( context->value_64bit ),
			          error );
			break;

		case 387:
			result = libpff_multi_value_get_value_utf8_string_size(
			          context->multi_value,
			          1,
			          NULL,
			          error );
			break;

		case 388:
			result = libpff_multi_value_get_value_utf8_string_size(
			          NULL,
			          1,
			          &( context->size ),
			          error );
			break;

		case 389:
			result = libpff_multi_value_get_value_utf8_string(
			          context->multi_value,
			          1,
			          NULL,
			          128,
			          error );
			break;

		case 390:
			result = libpff_multi_value_get_value_utf8_string(
			          context->multi_value,
			          1,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 391:
			result = libpff_multi_value_get_value_utf8_string(
			          NULL,
			          1,
			          context->data,
			          128,
			          error );
			break;

		case 392:
			result = libpff_multi_value_get_value_utf16_string_size(
			          context->multi_value,
			          1,
			          NULL,
			          error );
			break;

		case 393:
			result = libpff_multi_value_get_value_utf16_string_size(
			          NULL,
			          1,
			          &( context->size ),
			          error );
			break;

		case 394:
			result = libpff_multi_value_get_value_utf16_string(
			          context->multi_value,
			          1,
			          NULL,
			          64,
			          error );
			break;

		case 395:
			result = libpff_multi_value_get_value_utf16_string(
			          context->multi_value,
			          1,
			          context->utf16_data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 396:
			result = libpff_multi_value_get_value_utf16_string(
			          NULL,
			          1,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 397:
			result = libpff_multi_value_get_value_binary_data_size(
			          context->multi_value,
			          1,
			          NULL,
			          error );
			break;

		case 398:
			result = libpff_multi_value_get_value_binary_data_size(
			          NULL,
			          1,
			          &( context->size ),
			          error );
			break;

		case 399:
			result = libpff_multi_value_get_value_binary_data(
			          context->multi_value,
			          1,
			          NULL,
			          128,
			          error );
			break;

		case 400:
			result = libpff_multi_value_get_value_binary_data(
			          context->multi_value,
			          1,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 401:
			result = libpff_multi_value_get_value_binary_data(
			          NULL,
			          1,
			          context->data,
			          128,
			          error );
			break;

		case 402:
			result = libpff_multi_value_get_value_guid(
			          context->multi_value,
			          1,
			          NULL,
			          16,
			          error );
			break;

		case 403:
			result = libpff_multi_value_get_value_guid(
			          NULL,
			          1,
			          context->data,
			          16,
			          error );
			break;

		case 404:
			result = libpff_name_to_id_map_entry_get_type(
			          context->name_to_id_map_entry,
			          NULL,
			          error );
			break;

		case 405:
			result = libpff_name_to_id_map_entry_get_type(
			          NULL,
			          &( context->value_8bit ),
			          error );
			break;

		case 406:
			result = libpff_name_to_id_map_entry_get_number(
			          context->name_to_id_map_entry,
			          NULL,
			          error );
			break;

		case 407:
			result = libpff_name_to_id_map_entry_get_number(
			          NULL,
			          &( context->value_32bit ),
			          error );
			break;

		case 408:
			result = libpff_name_to_id_map_entry_get_utf8_string_size(
			          context->name_to_id_map_entry,
			          NULL,
			          error );
			break;

		case 409:
			result = libpff_name_to_id_map_entry_get_utf8_string_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 410:
			result = libpff_name_to_id_map_entry_get_utf8_string(
			          context->name_to_id_map_entry,
			          NULL,
			          128,
			          error );
			break;

		case 411:
			result = libpff_name_to_id_map_entry_get_utf8_string(
			          context->name_to_id_map_entry,
			          context->data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 412:
			result = libpff_name_to_id_map_entry_get_utf8_string(
			          NULL,
			          context->data,
			          128,
			          error );
			break;

		case 413:
			result = libpff_name_to_id_map_entry_get_utf16_string_size(
			          context->name_to_id_map_entry,
			          NULL,
			          error );
			break;

		case 414:
			result = libpff_name_to_id_map_entry_get_utf16_string_size(
			          NULL,
			          &( context->size ),
			          error );
			break;

		case 415:
			result = libpff_name_to_id_map_entry_get_utf16_string(
			          context->name_to_id_map_entry,
			          NULL,
			          64,
			          error );
			break;

		case 416:
			result = libpff_name_to_id_map_entry_get_utf16_string(
			          context->name_to_id_map_entry,
			          context->utf16_data,
			          (size_t) SSIZE_MAX + 1,
			          error );
			break;

		case 417:
			result = libpff_name_to_id_map_entry_get_utf16_string(
			          NULL,
			          context->utf16_data,
			          64,
			          error );
			break;

		case 418:
			result = libpff_name_to_id_map_entry_get_guid(
			          context->name_to_id_map_entry,
			          NULL,
			          16,
			          error );
			break;

		case 419:
			result = libpff_name_to_id_map_entry_get_guid(
			          NULL,
			          context->data,
			          16,
			          error );
			break;

		default:
			break;
	}
	return( result );
}

/* END of the functions that are called with invalid arguments
 */

/* Sets the number of calls of a read or memory function that succeed before one fails
 * failure_type 0: read, 1: malloc, 2: realloc, 3: memset, 4: memcpy
 * A number of -1 disables the failure
 * Returns the previous number
 */
int pff_test_synthetic_file_set_failure(
     int failure_type,
     int number )
{
	int previous_number = -1;

	if( failure_type == 0 )
	{
		previous_number                          = pff_test_synthetic_file_reads_before_fail;
		pff_test_synthetic_file_reads_before_fail = number;
	}
#if defined( HAVE_PFF_TEST_MEMORY )
	else if( failure_type == 1 )
	{
		previous_number                      = pff_test_malloc_attempts_before_fail;
		pff_test_malloc_attempts_before_fail = number;
	}
	else if( failure_type == 2 )
	{
		previous_number                       = pff_test_realloc_attempts_before_fail;
		pff_test_realloc_attempts_before_fail = number;
	}
	else if( failure_type == 3 )
	{
		previous_number                      = pff_test_memset_attempts_before_fail;
		pff_test_memset_attempts_before_fail = number;
	}
	else
	{
		previous_number                      = pff_test_memcpy_attempts_before_fail;
		pff_test_memcpy_attempts_before_fail = number;
	}
#endif
	return( previous_number );
}

/* Determines the next number of calls that succeed before one fails
 * After a number of calls only a sample of the calls fails, to limit the run time
 */
int pff_test_synthetic_file_get_next_test_number(
     int test_number )
{
	return( test_number + 1 + ( test_number / 400 ) );
}

/* Tests the operations with reads and memory functions that fail
 * Every failure must either be handled or result in an operation that does not succeed
 * Returns 1 if successful or 0 if not
 */
int pff_test_synthetic_file_failing_operations(
     void )
{
	libcerror_error_t *error = NULL;
	pff_test_image_t *image  = NULL;
	int failure_type         = 0;
	int has_failed           = 0;
	int number_of_types      = 1;
	int operation            = 0;
	int result               = 0;
	int test_number          = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	number_of_types = 5;
#endif

	result = pff_test_image_initialize(
	          &image,
	          PFF_TEST_IMAGE_TYPE_64BIT,
	          PFF_TEST_IMAGE_FLAG_DELETED_ITEMS );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( operation = 0;
	     operation < 7;
	     operation++ )
	{
		for( failure_type = 0;
		     failure_type < number_of_types;
		     failure_type++ )
		{
			/* Stops at the first number without a failure, for which the operation must succeed
			 */
			test_number = 0;

			do
			{
				pff_test_synthetic_file_set_failure(
				 failure_type,
				 test_number );

				result = pff_test_synthetic_file_operation(
				          operation,
				          image->data,
				          image->data_size,
				          &error );

				has_failed = ( pff_test_synthetic_file_set_failure(
				                failure_type,
				                -1 ) == -1 );

				if( result == 1 )
				{
					PFF_TEST_ASSERT_IS_NULL(
					 "error",
					 error );
				}
				else
				{
					PFF_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 -1 );

					PFF_TEST_ASSERT_EQUAL_INT(
					 "has_failed",
					 has_failed,
					 1 );

					/* Items that cannot be read can be reported as not available, without error
					 */
					if( error != NULL )
					{
						libcerror_error_free(
						 &error );
					}
				}
				test_number = pff_test_synthetic_file_get_next_test_number(
				               test_number );
			}
			while( has_failed != 0 );
		}
	}
	pff_test_image_free(
	 &image );

	return( 1 );

on_error:
	fprintf(
	 stderr,
	 "Operation: %d, failure type: %d, test number: %d\n",
	 operation,
	 failure_type,
	 test_number );

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	pff_test_image_free(
	 &image );

	return( 0 );
}

/* Opens the file and retrieves the target of the functions
 * Returns 1 if successful or -1 on error
 */
int pff_test_synthetic_file_context_open(
     pff_test_synthetic_file_context_t *context,
     int target,
     const uint8_t *data,
     size_t data_size,
     libcerror_error_t **error )
{
	uint32_t entry_type  = 0;
	int attachment_index = 0;
	int result           = 1;

	memory_set(
	 context,
	 0,
	 sizeof( pff_test_synthetic_file_context_t ) );

	if( pff_test_synthetic_file_open(
	     &( context->file ),
	     &( context->file_io_handle ),
	     data,
	     data_size,
	     error ) != 1 )
	{
		return( -1 );
	}
	switch( target )
	{
		case PFF_TEST_SYNTHETIC_FILE_TARGET_NONE:
			break;

		case PFF_TEST_SYNTHETIC_FILE_TARGET_ROOT_FOLDER:
			result = libpff_file_get_root_folder(
			          context->file,
			          &( context->item ),
			          error );
			break;

		case PFF_TEST_SYNTHETIC_FILE_TARGET_SUBTREE_FOLDER:
			result = libpff_file_get_item_by_identifier(
			          context->file,
			          PFF_TEST_IMAGE_IDENTIFIER_SUBTREE_FOLDER,
			          &( context->item ),
			          error );
			break;

		case PFF_TEST_SYNTHETIC_FILE_TARGET_INBOX_FOLDER:
			result = libpff_file_get_item_by_identifier(
			          context->file,
			          PFF_TEST_IMAGE_IDENTIFIER_INBOX_FOLDER,
			          &( context->item ),
			          error );
			break;

		case PFF_TEST_SYNTHETIC_FILE_TARGET_ASCII_MESSAGE:
			result = pff_test_synthetic_file_get_message(
			          context->file,
			          1,
			          &( context->item ),
			          error );
			break;

		case PFF_TEST_SYNTHETIC_FILE_TARGET_ORPHAN:
			result = libpff_file_get_orphan_item_by_index(
			          context->file,
			          0,
			          &( context->item ),
			          error );
			break;

		default:
			result = pff_test_synthetic_file_get_message(
			          context->file,
			          0,
			          &( context->item ),
			          error );
			break;
	}
	if( result != 1 )
	{
		return( -1 );
	}
	if( ( target == PFF_TEST_SYNTHETIC_FILE_TARGET_ATTACHMENT )
	 || ( target == PFF_TEST_SYNTHETIC_FILE_TARGET_EMBEDDED_ATTACHMENT )
	 || ( target == PFF_TEST_SYNTHETIC_FILE_TARGET_REFERENCE_ATTACHMENT )
	 || ( target == PFF_TEST_SYNTHETIC_FILE_TARGET_LARGE_ATTACHMENT )
	 || ( target == PFF_TEST_SYNTHETIC_FILE_TARGET_RECIPIENTS ) )
	{
		context->parent_item = context->item;
		context->item        = NULL;

		if( target == PFF_TEST_SYNTHETIC_FILE_TARGET_RECIPIENTS )
		{
			result = libpff_message_get_recipients(
			          context->parent_item,
			          &( context->item ),
			          error );
		}
		else
		{
			if( target == PFF_TEST_SYNTHETIC_FILE_TARGET_EMBEDDED_ATTACHMENT )
			{
				attachment_index = 1;
			}
			else if( target == PFF_TEST_SYNTHETIC_FILE_TARGET_REFERENCE_ATTACHMENT )
			{
				attachment_index = 2;
			}
			else if( target == PFF_TEST_SYNTHETIC_FILE_TARGET_LARGE_ATTACHMENT )
			{
				attachment_index = 3;
			}
			result = libpff_message_get_attachment(
			          context->parent_item,
			          attachment_index,
			          &( context->item ),
			          error );
		}
	}
	else if( ( target == PFF_TEST_SYNTHETIC_FILE_TARGET_RECORD_SET )
	      || ( target == PFF_TEST_SYNTHETIC_FILE_TARGET_RECORD_ENTRY )
	      || ( target == PFF_TEST_SYNTHETIC_FILE_TARGET_MULTI_VALUE )
	      || ( target == PFF_TEST_SYNTHETIC_FILE_TARGET_UNICODE_MULTI_VALUE )
	      || ( target == PFF_TEST_SYNTHETIC_FILE_TARGET_NAMED_ENTRY ) )
	{
		result = libpff_item_get_record_set_by_index(
		          context->item,
		          0,
		          &( context->record_set ),
		          error );

		if( ( result == 1 )
		 && ( target != PFF_TEST_SYNTHETIC_FILE_TARGET_RECORD_SET ) )
		{
			if( target == PFF_TEST_SYNTHETIC_FILE_TARGET_RECORD_ENTRY )
			{
				entry_type = 0x0037;
			}
			else if( target == PFF_TEST_SYNTHETIC_FILE_TARGET_MULTI_VALUE )
			{
				entry_type = 0x6009;
			}
			else if( target == PFF_TEST_SYNTHETIC_FILE_TARGET_UNICODE_MULTI_VALUE )
			{
				entry_type = 0x600d;
			}
			else
			{
				entry_type = 0x8554;
			}
			result = libpff_record_set_get_entry_by_type(
			          context->record_set,
			          entry_type,
			          0,
			          &( context->record_entry ),
			          LIBPFF_ENTRY_VALUE_FLAG_MATCH_ANY_VALUE_TYPE,
			          error );
		}
		if( result == 1 )
		{
			if( target == PFF_TEST_SYNTHETIC_FILE_TARGET_NAMED_ENTRY )
			{
				result = libpff_record_entry_get_name_to_id_map_entry(
				          context->record_entry,
				          &( context->name_to_id_map_entry ),
				          error );
			}
			else if( ( target == PFF_TEST_SYNTHETIC_FILE_TARGET_MULTI_VALUE )
			      || ( target == PFF_TEST_SYNTHETIC_FILE_TARGET_UNICODE_MULTI_VALUE ) )
			{
				result = libpff_record_entry_get_multi_value(
				          context->record_entry,
				          &( context->multi_value ),
				          error );
			}
		}
	}
	if( result != 1 )
	{
		return( -1 );
	}
	return( 1 );
}

/* Frees the values of a context and closes the file
 */
void pff_test_synthetic_file_context_close(
      pff_test_synthetic_file_context_t *context )
{
	if( context->multi_value != NULL )
	{
		libpff_multi_value_free(
		 &( context->multi_value ),
		 NULL );
	}
	if( context->record_entry != NULL )
	{
		libpff_record_entry_free(
		 &( context->record_entry ),
		 NULL );
	}
	if( context->record_set != NULL )
	{
		libpff_record_set_free(
		 &( context->record_set ),
		 NULL );
	}
	if( context->data_file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &( context->data_file_io_handle ),
		 NULL );
	}
	if( context->sub_item != NULL )
	{
		libpff_item_free(
		 &( context->sub_item ),
		 NULL );
	}
	if( context->item != NULL )
	{
		libpff_item_free(
		 &( context->item ),
		 NULL );
	}
	if( context->parent_item != NULL )
	{
		libpff_item_free(
		 &( context->parent_item ),
		 NULL );
	}
	pff_test_synthetic_file_close(
	 &( context->file ),
	 &( context->file_io_handle ) );
}

/* Determines the result of a function on its target without a failure
 * Returns 1 for successful, 0 for not available or -1 for a target that does not support the function
 */
int pff_test_synthetic_file_get_expected_result(
     int function_index )
{
	/* The results of 20 functions per row
	 */
	static const int8_t expected_results[ PFF_TEST_SYNTHETIC_FILE_NUMBER_OF_FUNCTIONS ] = {
		1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 1, 1, 1, 1, -1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, -1, 1, 1, 1, 1, 1, 1, -1, 1, 1, 1, 1, 1, 1, -1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, -1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, 1, 0, -1,
		-1, 1, -1, 1, 1, 1, 1, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1,
		0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0,
		1, 0, 0, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1,
		1, -1, -1, -1, -1, -1, -1, -1, -1, 1, 1, 1, 1, -1, -1, 1, 1, -1, -1, -1,
		-1, -1, -1, -1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, -1, -1, -1, -1, -1, 1,
		1, 1, 1, 1, -1, -1, -1, 1, 1, 1, 1, 1, 1, 1, 1, 1, -1, -1, -1, -1,
		1 };

	return( (int) expected_results[ function_index ] );
}

/* Tests every function with failing reads and memory functions, on a target that has
 * not yet read the values the function needs
 * A function that does not succeed must not set its output item, record set, record entry,
 * multi value or file IO handle
 * Returns 1 if successful or 0 if not
 */
int pff_test_synthetic_file_failing_functions(
     void )
{
	pff_test_synthetic_file_context_t context;

	libcerror_error_t *error            = NULL;
	libpff_multi_value_t *multi_value   = NULL;
	libpff_record_entry_t *record_entry = NULL;
	libpff_record_set_t *record_set     = NULL;
	pff_test_image_t *image             = NULL;
	int failure_type                    = 0;
	int function_index                  = 0;
	int has_failed                      = 0;
	int number_of_types                 = 1;
	int result                          = 0;
	int target                          = 0;
	int test_number                     = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	number_of_types = 5;
#endif

	memory_set(
	 &context,
	 0,
	 sizeof( pff_test_synthetic_file_context_t ) );

	result = pff_test_image_initialize(
	          &image,
	          PFF_TEST_IMAGE_TYPE_64BIT,
	          PFF_TEST_IMAGE_FLAG_DELETED_ITEMS );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( function_index = 0;
	     function_index < PFF_TEST_SYNTHETIC_FILE_NUMBER_OF_FUNCTIONS;
	     function_index++ )
	{
		target = pff_test_synthetic_file_get_target(
		          function_index );

		for( failure_type = 0;
		     failure_type < number_of_types;
		     failure_type++ )
		{
			/* Stops at the first number without a failure
			 */
			test_number = 0;

			do
			{
				result = pff_test_synthetic_file_context_open(
				          &context,
				          target,
				          image->data,
				          image->data_size,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				multi_value  = context.multi_value;
				record_entry = context.record_entry;
				record_set   = context.record_set;

				pff_test_synthetic_file_set_failure(
				 failure_type,
				 test_number );

				result = pff_test_synthetic_file_call_function(
				          &context,
				          function_index,
				          &error );

				has_failed = ( pff_test_synthetic_file_set_failure(
				                failure_type,
				                -1 ) == -1 );

				if( has_failed == 0 )
				{
					PFF_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 pff_test_synthetic_file_get_expected_result(
					  function_index ) );
				}
				if( result != 1 )
				{
					PFF_TEST_ASSERT_IS_NULL(
					 "sub_item",
					 context.sub_item );

					PFF_TEST_ASSERT_IS_NULL(
					 "data_file_io_handle",
					 context.data_file_io_handle );

					PFF_TEST_ASSERT_EQUAL_INT(
					 "multi_value",
					 ( context.multi_value == multi_value ),
					 1 );

					PFF_TEST_ASSERT_EQUAL_INT(
					 "record_entry",
					 ( context.record_entry == record_entry ),
					 1 );

					PFF_TEST_ASSERT_EQUAL_INT(
					 "record_set",
					 ( context.record_set == record_set ),
					 1 );

					if( error != NULL )
					{
						libcerror_error_free(
						 &error );
					}
				}
				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				pff_test_synthetic_file_context_close(
				 &context );

				test_number = pff_test_synthetic_file_get_next_test_number(
				               test_number );
			}
			while( has_failed != 0 );
		}
	}
	pff_test_image_free(
	 &image );

	return( 1 );

on_error:
	fprintf(
	 stderr,
	 "Function: %d, failure type: %d, test number: %d\n",
	 function_index,
	 failure_type,
	 test_number );

	if( error != NULL )
	{
		libcerror_error_backtrace_fprint(
		 error,
		 stderr );
		libcerror_error_free(
		 &error );
	}
	pff_test_synthetic_file_context_close(
	 &context );
	pff_test_image_free(
	 &image );

	return( 0 );
}

/* Tests the functions with invalid arguments and output arguments that are already set
 * Returns 1 if successful or 0 if not
 */
int pff_test_synthetic_file_invalid_arguments(
     void )
{
	pff_test_synthetic_file_context_t context;

	libcerror_error_t *error = NULL;
	pff_test_image_t *image  = NULL;
	int call_index           = 0;
	int is_set_twice         = 0;
	int result               = 0;

	memory_set(
	 &context,
	 0,
	 sizeof( pff_test_synthetic_file_context_t ) );

	result = pff_test_image_initialize(
	          &image,
	          PFF_TEST_IMAGE_TYPE_64BIT,
	          PFF_TEST_IMAGE_FLAG_DELETED_ITEMS );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( call_index = 0;
	     call_index < PFF_TEST_SYNTHETIC_FILE_NUMBER_OF_INVALID_CALLS;
	     call_index++ )
	{
		result = pff_test_synthetic_file_context_open(
		          &context,
		          pff_test_synthetic_file_get_invalid_call_target(
		           call_index ),
		          image->data,
		          image->data_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_synthetic_file_invalid_call(
		          &context,
		          call_index,
		          &is_set_twice,
		          &error );

		if( is_set_twice != 0 )
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = pff_test_synthetic_file_invalid_call(
			          &context,
			          call_index,
			          &is_set_twice,
			          &error );
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		pff_test_synthetic_file_context_close(
		 &context );
	}
	pff_test_image_free(
	 &image );

	return( 1 );

on_error:
	fprintf(
	 stderr,
	 "Invalid call: %d\n",
	 call_index );

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	pff_test_synthetic_file_context_close(
	 &context );
	pff_test_image_free(
	 &image );

	return( 0 );
}

/* A change of bytes in the data block of an item and the expected result
 */
typedef struct pff_test_synthetic_file_damage pff_test_synthetic_file_damage_t;

struct pff_test_synthetic_file_damage
{
	/* The descriptor identifier of the item
	 */
	uint32_t descriptor_identifier;

	/* The bytes to find and their replacement
	 */
	uint8_t pattern[ 8 ];
	uint8_t replacement[ 8 ];

	/* The size of the pattern
	 */
	size_t size;
};

/* Applies a change to the data block of an item
 * Returns 1 if successful or 0 if the pattern was not found
 */
int pff_test_synthetic_file_apply_damage(
     pff_test_image_t *image,
     const pff_test_synthetic_file_damage_t *damage )
{
	const pff_test_image_index_entry_t *block      = NULL;
	const pff_test_image_index_entry_t *descriptor = NULL;
	size_t data_offset                             = 0;
	int result                                     = 0;

	descriptor = pff_test_image_get_descriptor(
	              image,
	              damage->descriptor_identifier );

	if( descriptor == NULL )
	{
		return( 0 );
	}
	block = pff_test_image_get_block(
	         image,
	         descriptor->value );

	if( block == NULL )
	{
		return( 0 );
	}
	for( data_offset = block->value;
	     ( data_offset + damage->size ) <= (size_t) ( block->value + block->sub_value );
	     data_offset++ )
	{
		if( memory_compare(
		     &( image->data[ data_offset ] ),
		     damage->pattern,
		     damage->size ) == 0 )
		{
			memory_copy(
			 &( image->data[ data_offset ] ),
			 damage->replacement,
			 damage->size );

			result = 1;
		}
	}
	return( result );
}

/* Tests opening a file with a damaged name to ID map
 * Returns 1 if successful or 0 if not
 */
int pff_test_synthetic_file_damaged_name_to_id_map(
     void )
{
	static const pff_test_synthetic_file_damage_t damages[ 4 ] = {
		/* The class identifier of an entry is out of bounds
		 */
		{ 0x61, { 0x05, 0x80, 0x00, 0x00, 0x06, 0x00, 0x02, 0x00 }, { 0x05, 0x80, 0x00, 0x00, 0x00, 0x01, 0x02, 0x00 }, 8 },
		/* The string offset of an entry is out of bounds
		 */
		{ 0x61, { 0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0x01, 0x00 }, { 0x00, 0x00, 0x01, 0x00, 0x05, 0x00, 0x01, 0x00 }, 8 },
		/* The size of the string is 0
		 */
		{ 0x61, { 0x10, 0x00, 0x00, 0x00, 'K', 0x00, 'e', 0x00 }, { 0x00, 0x00, 0x00, 0x00, 'K', 0x00, 'e', 0x00 }, 8 },
		/* The class identifiers record entry is missing
		 */
		{ 0x61, { 0x02, 0x00, 0x02, 0x01 }, { 0x08, 0x00, 0x02, 0x01 }, 4 } };

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	pff_test_image_t *image          = NULL;
	int damage_index                 = 0;
	int result                       = 0;

	for( damage_index = 0;
	     damage_index < 4;
	     damage_index++ )
	{
		result = pff_test_image_initialize(
		          &image,
		          PFF_TEST_IMAGE_TYPE_64BIT,
		          0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_synthetic_file_apply_damage(
		          image,
		          &( damages[ damage_index ] ) );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_synthetic_file_open(
		          &file,
		          &file_io_handle,
		          image->data,
		          image->data_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "file",
		 file );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		pff_test_image_free(
		 &image );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	pff_test_synthetic_file_close(
	 &file,
	 &file_io_handle );
	pff_test_image_free(
	 &image );

	return( 0 );
}

/* Tests the functions on items with damaged values
 * Returns 1 if successful or 0 if not
 */
int pff_test_synthetic_file_damaged_values(
     void )
{
	static const pff_test_synthetic_file_damage_t damages[ 5 ] = {
		/* The container class of the inbox is a 32-bit integer
		 */
		{ PFF_TEST_IMAGE_IDENTIFIER_INBOX_FOLDER, { 0x13, 0x36, 0x1f, 0x00 }, { 0x13, 0x36, 0x03, 0x00 }, 4 },
		/* The message class of the first message is a 32-bit integer
		 */
		{ PFF_TEST_IMAGE_IDENTIFIER_FIRST_MESSAGE, { 0x1a, 0x00, 0x1f, 0x00 }, { 0x1a, 0x00, 0x03, 0x00 }, 4 },
		/* The sub folders table refers to a folder that does not exist
		 */
		{ 0x0000802dUL, { 0x42, 0x80, 0x00, 0x00 }, { 0x42, 0x99, 0x00, 0x00 }, 4 },
		/* The sub messages table refers to a message that does not exist
		 */
		{ 0x0000804eUL, { 0x24, 0x00, 0x20, 0x00 }, { 0x24, 0x99, 0x20, 0x00 }, 4 },
		/* The associated contents table refers to an item that does not exist
		 */
		{ 0x0000804fUL, { 0x28, 0x80, 0x00, 0x00 }, { 0x28, 0x99, 0x00, 0x00 }, 4 } };

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_item_t *item              = NULL;
	libpff_item_t *sub_item          = NULL;
	pff_test_image_t *image          = NULL;
	uint32_t identifier              = 0;
	uint8_t item_type                = 0;
	int damage_index                 = 0;
	int result                       = 0;

	for( damage_index = 0;
	     damage_index < 5;
	     damage_index++ )
	{
		result = pff_test_image_initialize(
		          &image,
		          PFF_TEST_IMAGE_TYPE_64BIT,
		          0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_synthetic_file_apply_damage(
		          image,
		          &( damages[ damage_index ] ) );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_synthetic_file_open(
		          &file,
		          &file_io_handle,
		          image->data,
		          image->data_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		identifier = damages[ damage_index ].descriptor_identifier;

		if( damage_index >= 2 )
		{
			/* The tables belong to the subtree and inbox folders
			 */
			identifier = ( damage_index == 2 ) ? PFF_TEST_IMAGE_IDENTIFIER_SUBTREE_FOLDER : PFF_TEST_IMAGE_IDENTIFIER_INBOX_FOLDER;
		}
		result = libpff_file_get_item_by_identifier(
		          file,
		          identifier,
		          &item,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		switch( damage_index )
		{
			case 0:
				result = libpff_folder_get_type(
				          item,
				          &item_type,
				          &error );
				break;

			case 1:
				result = libpff_item_get_type(
				          item,
				          &item_type,
				          &error );
				break;

			case 2:
				result = libpff_folder_get_sub_folder(
				          item,
				          0,
				          &sub_item,
				          &error );
				break;

			case 3:
				result = libpff_folder_get_sub_message(
				          item,
				          0,
				          &sub_item,
				          &error );
				break;

			default:
				result = libpff_folder_get_sub_associated_content(
				          item,
				          0,
				          &sub_item,
				          &error );
				break;
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "sub_item",
		 sub_item );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		result = libpff_item_free(
		          &item,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		pff_test_synthetic_file_close(
		 &file,
		 &file_io_handle );

		pff_test_image_free(
		 &image );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( sub_item != NULL )
	{
		libpff_item_free(
		 &sub_item,
		 NULL );
	}
	if( item != NULL )
	{
		libpff_item_free(
		 &item,
		 NULL );
	}
	pff_test_synthetic_file_close(
	 &file,
	 &file_io_handle );
	pff_test_image_free(
	 &image );

	return( 0 );
}

/* Tests opening a file IO handle with invalid arguments and a file that is already open
 * Returns 1 if successful or 0 if not
 */
int pff_test_synthetic_file_open_arguments(
     void )
{
	int access_flags[ 2 ]            = { 0, LIBPFF_ACCESS_FLAG_READ | LIBPFF_ACCESS_FLAG_WRITE };

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	pff_test_image_t *image          = NULL;
	int flags_index                  = 0;
	int result                       = 0;

	result = pff_test_image_initialize(
	          &image,
	          PFF_TEST_IMAGE_TYPE_64BIT,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_open(
	          &file,
	          &file_io_handle,
	          image->data,
	          image->data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Open a file that is already open
	 */
	result = libpff_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	libcerror_error_free(
	 &error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_file_open_file_io_handle(
	          file,
	          NULL,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	libcerror_error_free(
	 &error );

	for( flags_index = 0;
	     flags_index < 2;
	     flags_index++ )
	{
		result = libpff_file_open_file_io_handle(
		          file,
		          file_io_handle,
		          access_flags[ flags_index ],
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		libcerror_error_free(
		 &error );
	}
	/* The file can be opened again after the invalid calls
	 */
	result = libpff_file_open_file_io_handle(
	          file,
	          file_io_handle,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	pff_test_synthetic_file_close(
	 &file,
	 &file_io_handle );

	pff_test_image_free(
	 &image );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	pff_test_synthetic_file_close(
	 &file,
	 &file_io_handle );
	pff_test_image_free(
	 &image );

	return( 0 );
}

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc,
     wchar_t * const argv[] )
#else
int main(
     int argc,
     char * const argv[] )
#endif
{
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	pff_test_image_t *image          = NULL;
	int result                       = 0;

	/* With an argument the image is written to a file, to be used by other tests
	 */
	if( argc > 1 )
	{
		if( pff_test_image_initialize(
		     &image,
		     PFF_TEST_IMAGE_TYPE_64BIT,
		     PFF_TEST_IMAGE_FLAG_DELETED_ITEMS | PFF_TEST_IMAGE_FLAG_RECORD_ENTRIES_TREE ) != 1 )
		{
			return( EXIT_FAILURE );
		}
		result = pff_test_image_write_file(
		          image,
		          argv[ 1 ] );

		pff_test_image_free(
		 &image );

		return( ( result == 1 ) ? EXIT_SUCCESS : EXIT_FAILURE );
	}
	PFF_TEST_RUN(
	 "libpff_file_open_variants",
	 pff_test_synthetic_file_open_variants );

	PFF_TEST_RUN(
	 "libpff_file_recover_items",
	 pff_test_synthetic_file_recover );

	PFF_TEST_RUN(
	 "libpff_file_failing_operations",
	 pff_test_synthetic_file_failing_operations );

	PFF_TEST_RUN(
	 "libpff_file_open_file_io_handle",
	 pff_test_synthetic_file_open_arguments );

	PFF_TEST_RUN(
	 "libpff_damaged_name_to_id_map",
	 pff_test_synthetic_file_damaged_name_to_id_map );

	PFF_TEST_RUN(
	 "libpff_damaged_values",
	 pff_test_synthetic_file_damaged_values );

	PFF_TEST_RUN(
	 "libpff_invalid_arguments",
	 pff_test_synthetic_file_invalid_arguments );

	PFF_TEST_RUN(
	 "libpff_failing_functions",
	 pff_test_synthetic_file_failing_functions );

	result = pff_test_image_initialize(
	          &image,
	          PFF_TEST_IMAGE_TYPE_64BIT,
	          PFF_TEST_IMAGE_FLAG_RECORD_ENTRIES_TREE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_synthetic_file_open(
	          &file,
	          &file_io_handle,
	          image->data,
	          image->data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_RUN_WITH_ARGS(
	 "libpff_folder",
	 pff_test_synthetic_file_folders,
	 file );

	PFF_TEST_RUN_WITH_ARGS(
	 "libpff_message_values",
	 pff_test_synthetic_file_message_values,
	 file );

	PFF_TEST_RUN_WITH_ARGS(
	 "libpff_name_to_id_map",
	 pff_test_synthetic_file_named_properties,
	 file );

	PFF_TEST_RUN_WITH_ARGS(
	 "libpff_attachment",
	 pff_test_synthetic_file_attachments,
	 file );

	pff_test_synthetic_file_close(
	 &file,
	 &file_io_handle );

	pff_test_image_free(
	 &image );

	return( EXIT_SUCCESS );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	pff_test_synthetic_file_close(
	 &file,
	 &file_io_handle );
	pff_test_image_free(
	 &image );

	return( EXIT_FAILURE );
}
