/*******************************************************************************
* djinterp [container]                                       file_attributes.hpp
*
* Platform-independent file attributes, timestamps and metadata.
*   This header provides platform-independent representations of file
* attributes, timestamps, text encoding, and extended metadata. On Windows it
* maps to NTFS file attributes, WIN32_FIND_DATA, and the Shell property system.
* On POSIX it maps to struct stat, extended attributes (xattr), and MIME
* detection.
*   The design is enum-centric - attribute flags are bitfields, metadata
* categories are strongly-typed enumerations, and text encodings are a closed
* enum. All types are trivially copyable and fixed-size, suitable for storage in
* DArenaNode payloads.
*   Metadata population is OS-selectable, mirroring DFileTree<>. The backend is
* a policy chosen by a DOperatingSystem selector and gated by cfg_filesys.h:
* the native backend is always available, and naming a foreign one (e.g. the
* Win32 populator on Linux) is a compile error unless the matching
* D_CFG_FILESYS_ALLOW_* flag is set. This keeps the attribute layer consistent
* with the file_tree layer and prevents compiling code that can never run on the
* current host.
*   Contents:
*     - DFileEncoding          text encoding identification
*     - DFileAttrFlag          NTFS/POSIX attribute bitfield
*     - DFileDetail            extended metadata category enum
*     - DFileDetailGroup       grouping of detail categories
*     - DFileTimestamps        creation, modification, access times
*     - DFileMetadata          composite descriptor
*     - DWin32AttrPopulator    Win32 metadata backend (policy)
*     - DPosixAttrPopulator    POSIX metadata backend (policy)
*     - DNullAttrPopulator     no-op backend (policy)
*     - DBasicFileAttributes   population class, templated on a populator
*     - DFileAttributes<OS>    OS-selectable alias over DBasicFileAttributes
*     - file_attributes        back-compat alias = detected-backend form
*   Platform support:
*     - Win32    GetFileAttributesExW, GetFileInformationByHandle
*     - POSIX    lstat, listxattr (Linux), listxattr+XATTR_NOFOLLOW (macOS)
*
* HOW TO USE
* ----------
*   Include it and read a file's attributes with
* DFileAttributes<DOperatingSystem::X> (or the detected-backend form), getting
* its DFileAttrFlag bits, DFileTimestamps and DFileMetadata.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The D_CFG_FILESYS_ALLOW_* knobs (cfg_filesys.h) admit a foreign populator;
* the native one is always on. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/container/tree/file/file_attributes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.22
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PLATFORM HEADERS
    ----------------
2.  DFileEncoding
    -------------
3.  DFileEncoding UTILITIES
    -----------------------
4.  DFileAttrFlag
    -------------
    1.  NTFS-mapped flags (low 16 bits)
    2.  POSIX-only flags (bits 16-23)
    3.  Synthetic / derived (bits 24-31)
5.  DFileDetail
    -----------
    1.  Core / filesystem (0x00-)
    2.  Document (0x01-)
    3.  Image / photo (0x02-)
    4.  Audio / music (0x03-)
    5.  Video (0x04-)
    6.  Contact / communication (0x05-)
    7.  Email / message (0x06-)
    8.  Gps / location (0x07-)
    9.  Version / executable (0x08-)
    10. Sentinel
6.  DFileDetailGroup
    ----------------
7.  DFileTimestamps
    ---------------
8.  DFileMetadata
    -------------
    1.  Core
    2.  Permissions (POSIX)
    3.  Identity
    4.  Padding / reserved
    5.  Flag queries
9.  DBasicFileAttributes (population)
    ---------------------------------
    1.  Populate
    2.  Encoding detection
10. DWin32AttrPopulator
    -------------------
    1.  Win32 constants
11. DPosixAttrPopulator
    -------------------
    1.  Posix implementation
12. DNullAttrPopulator
    ------------------
13. attr_populator (DOperatingSystem -> populator policy)
    -----------------------------------------------------
14. file_attributes
    ---------------
*/

#ifndef DJINTERP_CONTAINER_TREE_FILE_ATTRIBUTES_HPP
#define DJINTERP_CONTAINER_TREE_FILE_ATTRIBUTES_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::strlen
#include <string>   // std::wstring, std::string
// djinterp
#include "../../../djinterp.hpp"        // framework root
#include "./fs_os.hpp"                  // DOperatingSystem
#include "./file_attributes_codes.hpp"  // its enums' values
// config
#include "../../../../config/cpp/container/tree/file/cfg_filesys.h"  // D_FILESYS_*
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                          // uint16_t, uint32_t,
                                                          // uint64_t


//==============================================================================
// 1.  PLATFORM HEADERS
//==============================================================================
// Pull in the system headers required by each ENABLED populator
// backend.  The native backend is always enabled (cfg_filesys.h);
// foreign backends only when the user has opted in, in which case the
// host must actually provide the corresponding headers.  Real syscall
// availability is still gated by raw predefines (_WIN32, __linux__,
// __APPLE__) inside the backends below — selection (which populator)
// and availability (which API the host has) are kept separate, exactly
// as in the file_tree layer.

#if D_FILESYS_ENABLE_WINDOWS && defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif  // WIN32_LEAN_AND_MEAN
    // windows
    #include <windows.h>  // GetFileAttributesExW, MultiByteToWideChar
#endif

#if ( D_FILESYS_ENABLE_POSIX || D_FILESYS_ENABLE_BSD    || \
      D_FILESYS_ENABLE_LINUX || D_FILESYS_ENABLE_APPLE  || \
      D_FILESYS_ENABLE_IOS ) && !defined(_WIN32)
    // posix
    #include <sys/stat.h>  // lstat, stat, S_ISDIR, S_ISLNK
    #include <unistd.h>    // ssize_t
    #if defined(__linux__) || defined(__APPLE__)
        // linux
        #include <sys/xattr.h>  // listxattr, XATTR_NOFOLLOW
    #endif
#endif

NS_DJINTERP


//==============================================================================
// 2.  DFileEncoding
//==============================================================================

// DFileEncoding
//   enum: identifies the text encoding of a file's content. Detection is
// heuristic — these values represent the best guess from a BOM or byte-pattern
// scan. Values: file_attributes_codes.hpp, 1.
enum DFileEncoding : re_std::uint8_t
{
    file_encoding_unknown      = D_FILE_ENCODING_UNKNOWN_V,

    // unicode family
    file_encoding_utf8         = D_FILE_ENCODING_UTF8_V,
    file_encoding_utf8_bom     = D_FILE_ENCODING_UTF8_BOM_V,
    file_encoding_utf16_le     = D_FILE_ENCODING_UTF16_LE_V,
    file_encoding_utf16_be     = D_FILE_ENCODING_UTF16_BE_V,
    file_encoding_utf32_le     = D_FILE_ENCODING_UTF32_LE_V,
    file_encoding_utf32_be     = D_FILE_ENCODING_UTF32_BE_V,

    // single-byte
    file_encoding_ascii        = D_FILE_ENCODING_ASCII_V,
    file_encoding_latin1       = D_FILE_ENCODING_LATIN1_V,
    file_encoding_windows_1252 = D_FILE_ENCODING_WINDOWS_1252_V,

    // east asian
    file_encoding_shift_jis    = D_FILE_ENCODING_SHIFT_JIS_V,
    file_encoding_euc_jp       = D_FILE_ENCODING_EUC_JP_V,
    file_encoding_gb2312       = D_FILE_ENCODING_GB2312_V,
    file_encoding_big5         = D_FILE_ENCODING_BIG5_V,
    file_encoding_euc_kr       = D_FILE_ENCODING_EUC_KR_V,

    // binary / non-text
    file_encoding_binary       = D_FILE_ENCODING_BINARY_V
};


//==============================================================================
// 3.  DFileEncoding UTILITIES
//==============================================================================

// file_encoding_name
//   returns a human-readable name for the given encoding.
D_STATIC_INLINE
const char*
file_encoding_name(
    DFileEncoding _enc
)
{
    switch (_enc)
    {
        case file_encoding_utf8:         return "UTF-8";
        case file_encoding_utf8_bom:     return "UTF-8 (BOM)";
        case file_encoding_utf16_le:     return "UTF-16 LE";
        case file_encoding_utf16_be:     return "UTF-16 BE";
        case file_encoding_utf32_le:     return "UTF-32 LE";
        case file_encoding_utf32_be:     return "UTF-32 BE";
        case file_encoding_ascii:        return "ASCII";
        case file_encoding_latin1:       return "ISO 8859-1";
        case file_encoding_windows_1252: return "Windows-1252";
        case file_encoding_shift_jis:    return "Shift-JIS";
        case file_encoding_euc_jp:       return "EUC-JP";
        case file_encoding_gb2312:       return "GB2312";
        case file_encoding_big5:         return "Big5";
        case file_encoding_euc_kr:       return "EUC-KR";
        case file_encoding_binary:       return "Binary";
        default:                         return "Unknown";
    }
}

// file_encoding_is_unicode
//   returns true if the encoding is a Unicode variant.
D_STATIC_INLINE
bool
file_encoding_is_unicode(
    DFileEncoding _enc
)
{
    return ( (_enc >= file_encoding_utf8) &&
             (_enc <= file_encoding_utf32_be) );
}

// detect_bom
//   examines the first bytes of a buffer and returns the encoding indicated by
// a byte-order mark, or file_encoding_unknown if no BOM is found.
D_STATIC_INLINE
DFileEncoding
detect_bom(
    const unsigned char* _data,
    std::size_t          _len
)
{
    if (_len >= 4)
    {
        // UTF-32 LE: FF FE 00 00
        if ( (_data[0] == 0xFF)  &&
             (_data[1] == 0xFE)  &&
             (_data[2] == 0x00)  &&
             (_data[3] == 0x00) )
        {
            return file_encoding_utf32_le;
        }

        // UTF-32 BE: 00 00 FE FF
        if ( (_data[0] == 0x00)  &&
             (_data[1] == 0x00)  &&
             (_data[2] == 0xFE)  &&
             (_data[3] == 0xFF) )
        {
            return file_encoding_utf32_be;
        }
    }

    if (_len >= 3)
    {
        // UTF-8 BOM: EF BB BF
        if ( (_data[0] == 0xEF)  &&
             (_data[1] == 0xBB)  &&
             (_data[2] == 0xBF) )
        {
            return file_encoding_utf8_bom;
        }
    }

    if (_len >= 2)
    {
        // UTF-16 LE: FF FE
        if ( (_data[0] == 0xFF) &&
             (_data[1] == 0xFE) )
        {
            return file_encoding_utf16_le;
        }

        // UTF-16 BE: FE FF
        if ( (_data[0] == 0xFE) &&
             (_data[1] == 0xFF) )
        {
            return file_encoding_utf16_be;
        }
    }

    return file_encoding_unknown;
}


//==============================================================================
// 4.  DFileAttrFlag
//==============================================================================

// DFileAttrFlag
//   enum: bitfield of file attributes. The values are chosen
// to map directly to NTFS FILE_ATTRIBUTE_* constants where applicable, with
// POSIX-only flags occupying the upper bits.
//
// On Windows these come from GetFileAttributesW or
// WIN32_FIND_DATA::dwFileAttributes. On POSIX they are synthesized from struct
// stat::st_mode. Values: file_attributes_codes.hpp, 2.
enum DFileAttrFlag : re_std::uint32_t
{
    // 4.1    NTFS-mapped flags (low 16 bits)
    //--------------------------------------------------------------------------
    file_attr_readonly      = D_FILE_ATTR_READONLY_V,
    file_attr_hidden        = D_FILE_ATTR_HIDDEN_V,
    file_attr_system        = D_FILE_ATTR_SYSTEM_V,
    file_attr_directory     = D_FILE_ATTR_DIRECTORY_V,
    file_attr_archive       = D_FILE_ATTR_ARCHIVE_V,
    file_attr_device        = D_FILE_ATTR_DEVICE_V,
    file_attr_normal        = D_FILE_ATTR_NORMAL_V,
    file_attr_temporary     = D_FILE_ATTR_TEMPORARY_V,
    file_attr_sparse        = D_FILE_ATTR_SPARSE_V,
    file_attr_reparse_point = D_FILE_ATTR_REPARSE_POINT_V,
    file_attr_compressed    = D_FILE_ATTR_COMPRESSED_V,
    file_attr_offline       = D_FILE_ATTR_OFFLINE_V,
    file_attr_not_indexed   = D_FILE_ATTR_NOT_INDEXED_V,
    file_attr_encrypted     = D_FILE_ATTR_ENCRYPTED_V,

    // 4.2    POSIX-only flags (bits 16-23)
    //--------------------------------------------------------------------------
    file_attr_setuid        = D_FILE_ATTR_SETUID_V,
    file_attr_setgid        = D_FILE_ATTR_SETGID_V,
    file_attr_sticky        = D_FILE_ATTR_STICKY_V,
    file_attr_symlink       = D_FILE_ATTR_SYMLINK_V,
    file_attr_pipe          = D_FILE_ATTR_PIPE_V,
    file_attr_socket        = D_FILE_ATTR_SOCKET_V,

    // 4.3    Synthetic / derived (bits 24-31)
    //--------------------------------------------------------------------------
    file_attr_executable    = D_FILE_ATTR_EXECUTABLE_V,
    file_attr_has_xattr     = D_FILE_ATTR_HAS_XATTR_V,
    file_attr_none          = D_FILE_ATTR_NONE_V
};

// D_FILE_ATTR_HAS
//   macro: tests whether a flag set contains a specific flag.
#define D_FILE_ATTR_HAS(_flags, _flag) \
    ( ((_flags) & (_flag)) != 0 )


//==============================================================================
// 5.  DFileDetail
//==============================================================================

// DFileDetail
//   enum: identifies a category of extended file metadata from the Windows
// Shell property system. On POSIX, a subset of these can be populated from
// xattr, EXIF, ID3, or similar sources — most will simply report as
// unavailable. Values are grouped by domain. The grouping enum
// DFileDetailGroup provides the domain classification.
//
// The enumerators below correspond to the columns available in the Windows
// Explorer "Choose Details" dialog. Values: file_attributes_codes.hpp, 3.
enum DFileDetail : re_std::uint16_t
{
    // 5.1    Core / filesystem (0x00-)
    //--------------------------------------------------------------------------
    file_detail_name                  = D_FILE_DETAIL_NAME_V,
    file_detail_size                  = D_FILE_DETAIL_SIZE_V,
    file_detail_type                  = D_FILE_DETAIL_TYPE_V,
    file_detail_date_modified         = D_FILE_DETAIL_DATE_MODIFIED_V,
    file_detail_date_created          = D_FILE_DETAIL_DATE_CREATED_V,
    file_detail_date_accessed         = D_FILE_DETAIL_DATE_ACCESSED_V,
    file_detail_attributes            = D_FILE_DETAIL_ATTRIBUTES_V,
    file_detail_owner                 = D_FILE_DETAIL_OWNER_V,
    file_detail_computer              = D_FILE_DETAIL_COMPUTER_V,
    file_detail_number                = D_FILE_DETAIL_NUMBER_V,
    file_detail_folder_path           = D_FILE_DETAIL_FOLDER_PATH_V,
    file_detail_folder_name           = D_FILE_DETAIL_FOLDER_NAME_V,
    file_detail_file_extension        = D_FILE_DETAIL_FILE_EXTENSION_V,
    file_detail_filename              = D_FILE_DETAIL_FILENAME_V,
    file_detail_content_status        = D_FILE_DETAIL_CONTENT_STATUS_V,
    file_detail_perceived_type        = D_FILE_DETAIL_PERCEIVED_TYPE_V,
    file_detail_kind                  = D_FILE_DETAIL_KIND_V,

    // 5.2    Document (0x01-)
    //--------------------------------------------------------------------------
    file_detail_title                 = D_FILE_DETAIL_TITLE_V,
    file_detail_subject               = D_FILE_DETAIL_SUBJECT_V,
    file_detail_categories            = D_FILE_DETAIL_CATEGORIES_V,
    file_detail_tags                  = D_FILE_DETAIL_TAGS_V,
    file_detail_comments              = D_FILE_DETAIL_COMMENTS_V,
    file_detail_authors               = D_FILE_DETAIL_AUTHORS_V,
    file_detail_last_saved_by         = D_FILE_DETAIL_LAST_SAVED_BY_V,
    file_detail_revision_number       = D_FILE_DETAIL_REVISION_NUMBER_V,
    file_detail_content_created       = D_FILE_DETAIL_CONTENT_CREATED_V,
    file_detail_date_last_saved       = D_FILE_DETAIL_DATE_LAST_SAVED_V,
    file_detail_program_name          = D_FILE_DETAIL_PROGRAM_NAME_V,
    file_detail_pages                 = D_FILE_DETAIL_PAGES_V,
    file_detail_word_count            = D_FILE_DETAIL_WORD_COUNT_V,
    file_detail_line_count            = D_FILE_DETAIL_LINE_COUNT_V,
    file_detail_total_editing_time    = D_FILE_DETAIL_TOTAL_EDITING_TIME_V,
    file_detail_template              = D_FILE_DETAIL_TEMPLATE_V,

    // 5.3    Image / photo (0x02-)
    //--------------------------------------------------------------------------
    file_detail_dimensions            = D_FILE_DETAIL_DIMENSIONS_V,
    file_detail_width                 = D_FILE_DETAIL_WIDTH_V,
    file_detail_height                = D_FILE_DETAIL_HEIGHT_V,
    file_detail_horizontal_resolution = D_FILE_DETAIL_HORIZONTAL_RESOLUTION_V,
    file_detail_vertical_resolution   = D_FILE_DETAIL_VERTICAL_RESOLUTION_V,
    file_detail_bit_depth             = D_FILE_DETAIL_BIT_DEPTH_V,
    file_detail_camera_maker          = D_FILE_DETAIL_CAMERA_MAKER_V,
    file_detail_camera_model          = D_FILE_DETAIL_CAMERA_MODEL_V,
    file_detail_date_taken            = D_FILE_DETAIL_DATE_TAKEN_V,
    file_detail_exposure_time         = D_FILE_DETAIL_EXPOSURE_TIME_V,
    file_detail_f_stop                = D_FILE_DETAIL_F_STOP_V,
    file_detail_flash_mode            = D_FILE_DETAIL_FLASH_MODE_V,
    file_detail_focal_length          = D_FILE_DETAIL_FOCAL_LENGTH_V,
    file_detail_focal_length_35mm     = D_FILE_DETAIL_FOCAL_LENGTH_35MM_V,
    file_detail_iso_speed             = D_FILE_DETAIL_ISO_SPEED_V,
    file_detail_metering_mode         = D_FILE_DETAIL_METERING_MODE_V,
    file_detail_orientation           = D_FILE_DETAIL_ORIENTATION_V,
    file_detail_white_balance         = D_FILE_DETAIL_WHITE_BALANCE_V,
    file_detail_exposure_bias         = D_FILE_DETAIL_EXPOSURE_BIAS_V,
    file_detail_exposure_program      = D_FILE_DETAIL_EXPOSURE_PROGRAM_V,
    file_detail_lens_maker            = D_FILE_DETAIL_LENS_MAKER_V,
    file_detail_lens_model            = D_FILE_DETAIL_LENS_MODEL_V,
    file_detail_subject_distance      = D_FILE_DETAIL_SUBJECT_DISTANCE_V,
    file_detail_light_source          = D_FILE_DETAIL_LIGHT_SOURCE_V,
    file_detail_max_aperture          = D_FILE_DETAIL_MAX_APERTURE_V,

    // 5.4    Audio / music (0x03-)
    //--------------------------------------------------------------------------
    file_detail_album                 = D_FILE_DETAIL_ALBUM_V,
    file_detail_album_artist          = D_FILE_DETAIL_ALBUM_ARTIST_V,
    file_detail_album_id              = D_FILE_DETAIL_ALBUM_ID_V,
    file_detail_contributing_artists  = D_FILE_DETAIL_CONTRIBUTING_ARTISTS_V,
    file_detail_genre                 = D_FILE_DETAIL_GENRE_V,
    file_detail_track_number          = D_FILE_DETAIL_TRACK_NUMBER_V,
    file_detail_disc_number           = D_FILE_DETAIL_DISC_NUMBER_V,
    file_detail_year                  = D_FILE_DETAIL_YEAR_V,
    file_detail_duration              = D_FILE_DETAIL_DURATION_V,
    file_detail_bit_rate              = D_FILE_DETAIL_BIT_RATE_V,
    file_detail_sample_rate           = D_FILE_DETAIL_SAMPLE_RATE_V,
    file_detail_sample_size           = D_FILE_DETAIL_SAMPLE_SIZE_V,
    file_detail_channel_count         = D_FILE_DETAIL_CHANNEL_COUNT_V,
    file_detail_beats_per_minute      = D_FILE_DETAIL_BEATS_PER_MINUTE_V,
    file_detail_composers             = D_FILE_DETAIL_COMPOSERS_V,
    file_detail_conductors            = D_FILE_DETAIL_CONDUCTORS_V,
    file_detail_initial_key           = D_FILE_DETAIL_INITIAL_KEY_V,
    file_detail_lyrics                = D_FILE_DETAIL_LYRICS_V,
    file_detail_mood                  = D_FILE_DETAIL_MOOD_V,
    file_detail_publisher             = D_FILE_DETAIL_PUBLISHER_V,
    file_detail_subtitle              = D_FILE_DETAIL_SUBTITLE_V,
    file_detail_audio_compression     = D_FILE_DETAIL_AUDIO_COMPRESSION_V,
    file_detail_is_protected          = D_FILE_DETAIL_IS_PROTECTED_V,
    file_detail_encoded_by            = D_FILE_DETAIL_ENCODED_BY_V,

    // 5.5    Video (0x04-)
    //--------------------------------------------------------------------------
    file_detail_frame_width           = D_FILE_DETAIL_FRAME_WIDTH_V,
    file_detail_frame_height          = D_FILE_DETAIL_FRAME_HEIGHT_V,
    file_detail_frame_rate            = D_FILE_DETAIL_FRAME_RATE_V,
    file_detail_total_bitrate         = D_FILE_DETAIL_TOTAL_BITRATE_V,
    file_detail_video_compression     = D_FILE_DETAIL_VIDEO_COMPRESSION_V,
    file_detail_data_rate             = D_FILE_DETAIL_DATA_RATE_V,
    file_detail_director              = D_FILE_DETAIL_DIRECTOR_V,
    file_detail_producer              = D_FILE_DETAIL_PRODUCER_V,
    file_detail_writer                = D_FILE_DETAIL_WRITER_V,

    // 5.6    Contact / communication (0x05-)
    //--------------------------------------------------------------------------
    file_detail_account_name          = D_FILE_DETAIL_ACCOUNT_NAME_V,
    file_detail_anniversary           = D_FILE_DETAIL_ANNIVERSARY_V,
    file_detail_assistant_name        = D_FILE_DETAIL_ASSISTANT_NAME_V,
    file_detail_assistant_phone       = D_FILE_DETAIL_ASSISTANT_PHONE_V,
    file_detail_birthday              = D_FILE_DETAIL_BIRTHDAY_V,
    file_detail_business_address      = D_FILE_DETAIL_BUSINESS_ADDRESS_V,
    file_detail_business_phone        = D_FILE_DETAIL_BUSINESS_PHONE_V,
    file_detail_call_number           = D_FILE_DETAIL_CALL_NUMBER_V,
    file_detail_car_phone             = D_FILE_DETAIL_CAR_PHONE_V,
    file_detail_city                  = D_FILE_DETAIL_CITY_V,
    file_detail_company               = D_FILE_DETAIL_COMPANY_V,
    file_detail_country               = D_FILE_DETAIL_COUNTRY_V,
    file_detail_department            = D_FILE_DETAIL_DEPARTMENT_V,
    file_detail_email_address         = D_FILE_DETAIL_EMAIL_ADDRESS_V,
    file_detail_first_name            = D_FILE_DETAIL_FIRST_NAME_V,
    file_detail_full_name             = D_FILE_DETAIL_FULL_NAME_V,
    file_detail_gender                = D_FILE_DETAIL_GENDER_V,
    file_detail_home_address          = D_FILE_DETAIL_HOME_ADDRESS_V,
    file_detail_home_phone            = D_FILE_DETAIL_HOME_PHONE_V,
    file_detail_im_address            = D_FILE_DETAIL_IM_ADDRESS_V,
    file_detail_job_title             = D_FILE_DETAIL_JOB_TITLE_V,
    file_detail_last_name             = D_FILE_DETAIL_LAST_NAME_V,
    file_detail_mailing_address       = D_FILE_DETAIL_MAILING_ADDRESS_V,
    file_detail_middle_name           = D_FILE_DETAIL_MIDDLE_NAME_V,
    file_detail_mobile_phone          = D_FILE_DETAIL_MOBILE_PHONE_V,
    file_detail_nickname              = D_FILE_DETAIL_NICKNAME_V,
    file_detail_office_location       = D_FILE_DETAIL_OFFICE_LOCATION_V,
    file_detail_pager                 = D_FILE_DETAIL_PAGER_V,
    file_detail_po_box                = D_FILE_DETAIL_PO_BOX_V,
    file_detail_postal_code           = D_FILE_DETAIL_POSTAL_CODE_V,
    file_detail_state_province        = D_FILE_DETAIL_STATE_PROVINCE_V,
    file_detail_suffix                = D_FILE_DETAIL_SUFFIX_V,
    file_detail_web_page              = D_FILE_DETAIL_WEB_PAGE_V,

    // 5.7    Email / message (0x06-)
    //--------------------------------------------------------------------------
    file_detail_attachments           = D_FILE_DETAIL_ATTACHMENTS_V,
    file_detail_bcc_address           = D_FILE_DETAIL_BCC_ADDRESS_V,
    file_detail_cc_address            = D_FILE_DETAIL_CC_ADDRESS_V,
    file_detail_conversation_id       = D_FILE_DETAIL_CONVERSATION_ID_V,
    file_detail_date_received         = D_FILE_DETAIL_DATE_RECEIVED_V,
    file_detail_date_sent             = D_FILE_DETAIL_DATE_SENT_V,
    file_detail_flag_status           = D_FILE_DETAIL_FLAG_STATUS_V,
    file_detail_from_address          = D_FILE_DETAIL_FROM_ADDRESS_V,
    file_detail_has_attachments       = D_FILE_DETAIL_HAS_ATTACHMENTS_V,
    file_detail_importance            = D_FILE_DETAIL_IMPORTANCE_V,
    file_detail_is_read               = D_FILE_DETAIL_IS_READ_V,
    file_detail_to_address            = D_FILE_DETAIL_TO_ADDRESS_V,

    // 5.8    Gps / location (0x07-)
    //--------------------------------------------------------------------------
    file_detail_gps_latitude          = D_FILE_DETAIL_GPS_LATITUDE_V,
    file_detail_gps_longitude         = D_FILE_DETAIL_GPS_LONGITUDE_V,
    file_detail_gps_altitude          = D_FILE_DETAIL_GPS_ALTITUDE_V,

    // 5.9    Version / executable (0x08-)
    //--------------------------------------------------------------------------
    file_detail_file_version          = D_FILE_DETAIL_FILE_VERSION_V,
    file_detail_product_name          = D_FILE_DETAIL_PRODUCT_NAME_V,
    file_detail_product_version       = D_FILE_DETAIL_PRODUCT_VERSION_V,
    file_detail_file_description      = D_FILE_DETAIL_FILE_DESCRIPTION_V,
    file_detail_copyright             = D_FILE_DETAIL_COPYRIGHT_V,
    file_detail_company_name          = D_FILE_DETAIL_COMPANY_NAME_V,
    file_detail_language              = D_FILE_DETAIL_LANGUAGE_V,
    file_detail_link_target           = D_FILE_DETAIL_LINK_TARGET_V,

    // 5.10   Sentinel
    //--------------------------------------------------------------------------
    file_detail_none                  = D_FILE_DETAIL_NONE_V
};


//==============================================================================
// 6.  DFileDetailGroup
//==============================================================================

// DFileDetailGroup
//   enum: the domain group that a DFileDetail belongs to. Derived by masking
// the high byte of the DFileDetail value. Values:
// file_attributes_codes.hpp, 4.
enum DFileDetailGroup : re_std::uint8_t
{
    file_detail_group_core     = D_FILE_DETAIL_GROUP_CORE_V,
    file_detail_group_document = D_FILE_DETAIL_GROUP_DOCUMENT_V,
    file_detail_group_image    = D_FILE_DETAIL_GROUP_IMAGE_V,
    file_detail_group_audio    = D_FILE_DETAIL_GROUP_AUDIO_V,
    file_detail_group_video    = D_FILE_DETAIL_GROUP_VIDEO_V,
    file_detail_group_contact  = D_FILE_DETAIL_GROUP_CONTACT_V,
    file_detail_group_email    = D_FILE_DETAIL_GROUP_EMAIL_V,
    file_detail_group_gps      = D_FILE_DETAIL_GROUP_GPS_V,
    file_detail_group_version  = D_FILE_DETAIL_GROUP_VERSION_V,
    file_detail_group_unknown  = D_FILE_DETAIL_GROUP_UNKNOWN_V
};

// file_detail_to_group
//   returns the group of a DFileDetail value.
D_STATIC_INLINE
DFileDetailGroup
file_detail_to_group(
    DFileDetail _detail
)
{
    re_std::uint8_t high = static_cast<re_std::uint8_t>(
        (static_cast<re_std::uint16_t>(_detail) >> 8) & 0xFF);

    if (high <= 0x08)
    {
        return static_cast<DFileDetailGroup>(high);
    }

    return file_detail_group_unknown;
}

// file_detail_group_name
//   returns a human-readable name for the given group.
D_STATIC_INLINE
const char*
file_detail_group_name(
    DFileDetailGroup _group
)
{
    switch (_group)
    {
        case file_detail_group_core:     return "Core";
        case file_detail_group_document: return "Document";
        case file_detail_group_image:    return "Image";
        case file_detail_group_audio:    return "Audio";
        case file_detail_group_video:    return "Video";
        case file_detail_group_contact:  return "Contact";
        case file_detail_group_email:    return "Email";
        case file_detail_group_gps:      return "GPS";
        case file_detail_group_version:  return "Version";
        default:                         return "Unknown";
    }
}


//==============================================================================
// 7.  DFileTimestamps
//==============================================================================

// DFileTimestamps
//   struct: platform-independent timestamp representation. All values are in
// nanoseconds since the Unix epoch (1970-01-01T00:00:00Z). A value of 0
// indicates "not available".
struct DFileTimestamps
{
    re_std::uint64_t m_created;        // birth time (btime)
    re_std::uint64_t m_modified;       // last data modification
    re_std::uint64_t m_accessed;       // last access
    re_std::uint64_t m_changed;        // last metadata change (POSIX ctime)

    // DFileTimestamps (default)
    DFileTimestamps()
        : m_created   (0),
          m_modified  (0),
          m_accessed  (0),
          m_changed   (0)
    {}
};


//==============================================================================
// 8.  DFileMetadata
//==============================================================================

// DFileMetadata
//   struct: composite descriptor holding all portable file attributes.
// Fixed-size and trivially copyable —
// suitable for storage in DArenaNode payloads alongside or replacing
// file_entry.
struct DFileMetadata
{

    // 8.1    Core
    //--------------------------------------------------------------------------
    re_std::uint64_t    size;
    DFileTimestamps     m_timestamps;
    re_std::uint32_t    m_attr_flags;     // OR'd DFileAttrFlag
    DFileEncoding       m_encoding;

    // 8.2    Permissions (POSIX)
    //--------------------------------------------------------------------------
    re_std::uint16_t    m_mode;           // raw st_mode (0 on Win)
    re_std::uint32_t    m_uid;            // owner user id
    re_std::uint32_t    m_gid;            // owner group id

    // 8.3    Identity
    //--------------------------------------------------------------------------
    re_std::uint64_t    m_inode;          // st_ino (POSIX) / file index (Win)
    re_std::uint32_t    m_link_count;     // st_nlink / number of hard links
    re_std::uint64_t    m_device;         // st_dev (POSIX) / vol. serial (Win)

    // 8.4    Padding / reserved
    //--------------------------------------------------------------------------
    re_std::uint8_t     m_pad[3];

    // DFileMetadata (default)
    DFileMetadata()
        : size          (0),
          m_timestamps    (),
          m_attr_flags    (file_attr_none),
          m_encoding      (file_encoding_unknown),
          m_mode          (0),
          m_uid           (0),
          m_gid           (0),
          m_inode         (0),
          m_link_count    (0),
          m_device        (0),
          m_pad          {}
    {}

    // 8.5    Flag queries
    //--------------------------------------------------------------------------
    // has_flag
    //   returns true if the specified attribute flag is set.
    bool has_flag(
        DFileAttrFlag _flag
    ) const
    {
        return D_FILE_ATTR_HAS(m_attr_flags,
                               _flag);
    }

    // is_readonly
    bool is_readonly() const
    {
        return has_flag(file_attr_readonly);
    }

    // is_hidden
    bool is_hidden() const
    {
        return has_flag(file_attr_hidden);
    }

    // is_system
    bool is_system() const
    {
        return has_flag(file_attr_system);
    }

    // is_directory
    bool is_directory() const
    {
        return has_flag(file_attr_directory);
    }

    // is_symlink
    bool is_symlink() const
    {
        return has_flag(file_attr_symlink);
    }

    // is_compressed
    bool is_compressed() const
    {
        return has_flag(file_attr_compressed);
    }

    // is_encrypted
    bool is_encrypted() const
    {
        return has_flag(file_attr_encrypted);
    }

    // is_executable
    bool is_executable() const
    {
        return has_flag(file_attr_executable);
    }
};


//==============================================================================
// 9.  DBasicFileAttributes (population)
//==============================================================================

// DBasicFileAttributes
//   class: metadata population, parameterized on a populator policy. The
// populator supplies populate_impl(path, out); this class adds the public,
// OS-independent surface (the populate() entry points and the
// encoding-detection helpers). DFileAttributes<OS> below binds a concrete
// populator chosen by a DOperatingSystem selector.
template<typename Populator>
class DBasicFileAttributes
{
public:

    using populator_type = Populator;

    // 9.1    Populate
    //--------------------------------------------------------------------------
    // populate
    //   fills _out with metadata from the file at _path. Returns true on
    // success, false on failure.
    static
    bool populate(
        const char*    _path,
        DFileMetadata& _out
    )
    {
        _out = DFileMetadata();

        return Populator::populate_impl(_path,
                                        _out);
    }

    // populate (std::string overload)
    static
    bool populate(
        const std::string& _path,
        DFileMetadata&     _out
    )
    {
        return populate(_path.c_str(),
                        _out);
    }

    // 9.2    Encoding detection
    //--------------------------------------------------------------------------
    // detect_encoding
    //   performs BOM detection on the first _len bytes of _data. Returns the
    // detected encoding, or file_encoding_unknown if no BOM is found. A more
    // thorough heuristic (byte-frequency, UTF-8 validation) can be layered on
    // top.
    static
    DFileEncoding detect_encoding(
        const unsigned char* _data,
        std::size_t          _len
    )
    {
        // try BOM first.
        DFileEncoding bom = detect_bom(_data,
                                       _len);

        if (bom != file_encoding_unknown)
        {
            return bom;
        }

        // heuristic: check for null bytes (binary indicator).
        bool has_null  = false;
        bool has_high  = false;
        bool valid_utf8 = true;

        std::size_t scan_len = (_len > 8192) ? 8192 : _len;
        std::size_t i = 0;

        while (i < scan_len)
        {
            unsigned char c = _data[i];

            if (c == 0x00)
            {
                has_null = true;
                break;
            }

            if (c > 0x7F)
            {
                has_high = true;

                // validate UTF-8 sequence.
                std::size_t seq_len = 0;

                if ((c & 0xE0) == 0xC0)
                {
                    seq_len = 2;
                }
                else if ((c & 0xF0) == 0xE0)
                {
                    seq_len = 3;
                }
                else if ((c & 0xF8) == 0xF0)
                {
                    seq_len = 4;
                }
                else
                {
                    valid_utf8 = false;
                    ++i;
                    continue;
                }

                if (i + seq_len > scan_len)
                {
                    break;
                }

                for (std::size_t j = 1; j < seq_len; ++j)
                {
                    if ((_data[i + j] & 0xC0) != 0x80)
                    {
                        valid_utf8 = false;
                        break;
                    }
                }

                i += seq_len;
                continue;
            }

            ++i;
        }

        if (has_null)
        {
            return file_encoding_binary;
        }

        if (!has_high)
        {
            return file_encoding_ascii;
        }

        if (valid_utf8)
        {
            return file_encoding_utf8;
        }

        // could be Latin-1, Windows-1252, or another single-byte encoding —
        // caller may refine.
        return file_encoding_unknown;
    }
};


//==============================================================================
// 10. DWin32AttrPopulator
//==============================================================================

#if D_FILESYS_ENABLE_WINDOWS && defined(_WIN32)

// DWin32AttrPopulator
//   policy: populates DFileMetadata from Win32 queries (GetFileAttributesExW +
// GetFileInformationByHandle).
struct DWin32AttrPopulator
{

    // 10.1   Win32 constants
    //--------------------------------------------------------------------------
    // WINDOWS_TICK
    //   constant: number of 100-ns intervals per second.
    static D_CONSTEXPR re_std::uint64_t WINDOWS_TICK
        = UINT64_C(10000000);

    // EPOCH_DIFFERENCE
    //   constant: 100-ns intervals between the Windows epoch (1601-01-01) and
    // the Unix epoch (1970-01-01).
    static D_CONSTEXPR re_std::uint64_t EPOCH_DIFFERENCE
        = UINT64_C(116444736000000000);

    // filetime_to_ns
    //   converts a FILETIME to nanoseconds since Unix epoch.
    D_STATIC_INLINE
    re_std::uint64_t filetime_to_ns(
        const FILETIME& _ft
    )
    {
        re_std::uint64_t ticks =
            (static_cast<re_std::uint64_t>(_ft.dwHighDateTime) << 32) |
            static_cast<re_std::uint64_t>(_ft.dwLowDateTime);

        if (ticks < EPOCH_DIFFERENCE)
        {
            return 0;
        }

        // convert 100-ns ticks to nanoseconds.
        return (ticks - EPOCH_DIFFERENCE) * 100;
    }

    // widen
    //   converts a UTF-8 string to a wide string for Win32 APIs.
    D_STATIC_INLINE
    std::wstring widen(
        const char* _utf8
    )
    {
        if ( (_utf8 == nullptr) ||
             (_utf8[0] == '\0') )
        {
            return std::wstring();
        }

        int len = static_cast<int>(std::strlen(_utf8));

        int needed = MultiByteToWideChar(CP_UTF8,
                                         0,
                                         _utf8,
                                         len,
                                         nullptr,
                                         0);

        std::wstring out(static_cast<std::size_t>(needed),
                         L'\0');

        MultiByteToWideChar(CP_UTF8,
                            0,
                            _utf8,
                            len,
                            &out[0],
                            needed);

        return out;
    }

    // is_executable_extension
    //   returns true if _path ends with a known executable extension.
    D_STATIC_INLINE
    bool is_executable_extension(
        const char* _path
    )
    {
        const char* dot = nullptr;
        const char* p   = _path;

        while (*p != '\0')
        {
            if (*p == '.')
            {
                dot = p;
            }

            ++p;
        }

        if (dot == nullptr)
        {
            return false;
        }

        ++dot;  // skip the dot

        // case-insensitive compare for common extensions.
        auto eq3 = [](const char* a, const char* b) -> bool
        {
            return ( ((a[0] | 0x20) == b[0])  &&
                     ((a[1] | 0x20) == b[1])  &&
                     ((a[2] | 0x20) == b[2])  &&
                     (a[3] == '\0') );
        };

        if (eq3(dot,
                "exe"))
        {
            return true;
        }

        if (eq3(dot,
                "com"))
        {
            return true;
        }

        if (eq3(dot,
                "bat"))
        {
            return true;
        }

        if (eq3(dot,
                "cmd"))
        {
            return true;
        }

        if (eq3(dot,
                "msi"))
        {
            return true;
        }

        if (eq3(dot,
                "scr"))
        {
            return true;
        }

        if (eq3(dot,
                "ps1"))
        {
            return true;
        }

        return false;
    }

    // populate_impl (Win32)
    D_STATIC_INLINE
    bool populate_impl(
        const char*    _path,
        DFileMetadata& _out
    )
    {
        std::wstring wide = widen(_path);

        WIN32_FILE_ATTRIBUTE_DATA fad;

        if (!GetFileAttributesExW(wide.c_str(),
                                  GetFileExInfoStandard,
                                  &fad))
        {
            return false;
        }

        // size
        _out.size =
            (static_cast<re_std::uint64_t>(fad.nFileSizeHigh) << 32) |
            static_cast<re_std::uint64_t>(fad.nFileSizeLow);

        // timestamps
        _out.m_timestamps.m_created  = filetime_to_ns(fad.ftCreationTime);
        _out.m_timestamps.m_modified = filetime_to_ns(fad.ftLastWriteTime);
        _out.m_timestamps.m_accessed = filetime_to_ns(fad.ftLastAccessTime);
        _out.m_timestamps.m_changed  =
            _out.m_timestamps.m_modified; // Win32 has no ctime

        // NTFS attribute flags (direct mapping).
        _out.m_attr_flags = fad.dwFileAttributes;

        // synthesize portable flags.
        if (fad.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
        {
            _out.m_attr_flags |= file_attr_symlink;
        }

        if (is_executable_extension(_path))
        {
            _out.m_attr_flags |= file_attr_executable;
        }

        // identity — requires a handle for file index.
        HANDLE hFile = CreateFileW(
            wide.c_str(),
            0,                          // no access needed
            FILE_SHARE_READ |
            FILE_SHARE_WRITE |
            FILE_SHARE_DELETE,
            nullptr,
            OPEN_EXISTING,
            FILE_FLAG_BACKUP_SEMANTICS, // required for dirs
            nullptr
        );

        if (hFile != INVALID_HANDLE_VALUE)
        {
            BY_HANDLE_FILE_INFORMATION bhfi;

            if (GetFileInformationByHandle(hFile,
                                           &bhfi))
            {
                _out.m_inode =
                    (static_cast<re_std::uint64_t>(bhfi.nFileIndexHigh) << 32) |
                    static_cast<re_std::uint64_t>(bhfi.nFileIndexLow);

                _out.m_link_count = bhfi.nNumberOfLinks;
                _out.m_device     = bhfi.dwVolumeSerialNumber;
            }

            CloseHandle(hFile);
        }

        return true;
    }
};

#endif  // D_FILESYS_ENABLE_WINDOWS && _WIN32


//==============================================================================
// 11. DPosixAttrPopulator
//==============================================================================

#if ( D_FILESYS_ENABLE_POSIX || D_FILESYS_ENABLE_BSD    || \
      D_FILESYS_ENABLE_LINUX || D_FILESYS_ENABLE_APPLE  || \
      D_FILESYS_ENABLE_IOS ) && !defined(_WIN32)

// DPosixAttrPopulator
//   policy: populates DFileMetadata from POSIX queries (lstat plus optional
// listxattr). Birth time is filled on platforms that expose it (macOS
// st_birthtimespec); plain Linux leaves created == 0 unless a statx layer is
// added separately.
struct DPosixAttrPopulator
{

    // 11.1   Posix implementation
    //--------------------------------------------------------------------------
    // timespec_to_ns
    //   converts a struct timespec to nanoseconds since epoch.
    D_STATIC_INLINE
    re_std::uint64_t timespec_to_ns(
        const struct timespec& _ts
    )
    {
        return static_cast<re_std::uint64_t>(_ts.tv_sec)
               * UINT64_C(1000000000)
             + static_cast<re_std::uint64_t>(_ts.tv_nsec);
    }

    // populate_impl (POSIX)
    D_STATIC_INLINE
    bool populate_impl(
        const char*    _path,
        DFileMetadata& _out
    )
    {
        struct stat st;

        if (lstat(_path,
                  &st) != 0)
        {
            return false;
        }

        // size
        _out.size = static_cast<re_std::uint64_t>(st.st_size);

        // timestamps
        //   platforms vary in which timespec fields they expose.
        #if defined(__APPLE__)
            _out.m_timestamps.m_modified = timespec_to_ns(st.st_mtimespec);
            _out.m_timestamps.m_accessed = timespec_to_ns(st.st_atimespec);
            _out.m_timestamps.m_changed  = timespec_to_ns(st.st_ctimespec);
            _out.m_timestamps.m_created  = timespec_to_ns(st.st_birthtimespec);
        #elif defined(__linux__)
            _out.m_timestamps.m_modified = timespec_to_ns(st.st_mtim);
            _out.m_timestamps.m_accessed = timespec_to_ns(st.st_atim);
            _out.m_timestamps.m_changed  = timespec_to_ns(st.st_ctim);
            _out.m_timestamps.m_created  = 0;  // no birth time on most Linux fs
            // statx() could provide stx_btime on Linux 4.11+ / ext4/btrfs;
            // layered on separately if needed.
        #else
            // generic POSIX fall (seconds only)
            _out.m_timestamps.m_modified =
                static_cast<re_std::uint64_t>(st.st_mtime)
                * UINT64_C(1000000000);
            _out.m_timestamps.m_accessed =
                static_cast<re_std::uint64_t>(st.st_atime)
                * UINT64_C(1000000000);
            _out.m_timestamps.m_changed  =
                static_cast<re_std::uint64_t>(st.st_ctime)
                * UINT64_C(1000000000);
            _out.m_timestamps.m_created  = 0;
        #endif

        // raw mode and ownership
        _out.m_mode = static_cast<re_std::uint16_t>(st.st_mode & 0xFFFF);
        _out.m_uid  = static_cast<re_std::uint32_t>(st.st_uid);
        _out.m_gid  = static_cast<re_std::uint32_t>(st.st_gid);

        // identity
        _out.m_inode      = static_cast<re_std::uint64_t>(st.st_ino);
        _out.m_link_count = static_cast<re_std::uint32_t>(st.st_nlink);
        _out.m_device     = static_cast<re_std::uint64_t>(st.st_dev);

        // synthesize attribute flags from st_mode.
        re_std::uint32_t flags = file_attr_none;

        if (S_ISDIR(st.st_mode))
        {
            flags |= file_attr_directory;
        }

        if (S_ISLNK(st.st_mode))
        {
            flags |= file_attr_symlink |
                     file_attr_reparse_point;
        }

        if ( (S_ISBLK(st.st_mode)) ||
             (S_ISCHR(st.st_mode)) )
        {
            flags |= file_attr_device;
        }

        #ifdef S_ISFIFO
        if (S_ISFIFO(st.st_mode))
        {
            flags |= file_attr_pipe;
        }
        #endif  // S_ISFIFO
        #ifdef S_ISSOCK
        if (S_ISSOCK(st.st_mode))
        {
            flags |= file_attr_socket;
        }
        #endif  // S_ISSOCK

        if (!(st.st_mode & S_IWUSR))
        {
            flags |= file_attr_readonly;
        }

        if (st.st_mode & (S_IXUSR | S_IXGRP | S_IXOTH))
        {
            flags |= file_attr_executable;
        }

        if (st.st_mode & S_ISUID)
        {
            flags |= file_attr_setuid;
        }

        if (st.st_mode & S_ISGID)
        {
            flags |= file_attr_setgid;
        }

        #ifdef S_ISVTX
        if (st.st_mode & S_ISVTX)
        {
            flags |= file_attr_sticky;
        }
        #endif  // S_ISVTX

        // hidden: POSIX convention — name starts with '.'.
        // Caller must check this separately as we only have the path here, not
        // a guaranteed leaf name.
        {
            const char* leaf = _path;
            const char* p    = _path;

            while (*p != '\0')
            {
                if (*p == '/')
                {
                    leaf = p + 1;
                }

                ++p;
            }

            if ( (leaf[0] == '.') &&
                 (leaf[1] != '\0') )
            {
                // skip "." and ".." (already filtered upstream)
                if (!( (leaf[1] == '.') &&
                       (leaf[2] == '\0') ))
                {
                    flags |= file_attr_hidden;
                }
            }
        }

        // extended attributes
        #if defined(__linux__)
        {
            ssize_t xlen = listxattr(_path,
                                     nullptr,
                                     0);

            if (xlen > 0)
            {
                flags |= file_attr_has_xattr;
            }
        }
        #elif defined(__APPLE__)
        {
            ssize_t xlen = listxattr(_path,
                                     nullptr,
                                     0,
                                     XATTR_NOFOLLOW);

            if (xlen > 0)
            {
                flags |= file_attr_has_xattr;
            }
        }
        #endif

        _out.m_attr_flags = flags;

        return true;
    }
};

#endif  // posix family enabled && !_WIN32


//==============================================================================
// 12. DNullAttrPopulator
//==============================================================================

// DNullAttrPopulator
//   policy: the fallback populator. Compiles everywhere and reports failure
// (leaving _out default-constructed). Bound to
// DOperatingSystem::none, and used as the dependent type past the
// disabled-selector static_assert below so diagnostics stay focused.
struct DNullAttrPopulator
{
    static
    bool populate_impl(
        const char*    /*_path*/,
        DFileMetadata& /*_out*/
    )
    {
        return false;
    }
};


//==============================================================================
// 13. attr_populator (DOperatingSystem -> populator policy)
//==============================================================================

// disabled_attr_backend_selected
//   trait: dependent-false helper so the primary attr_populator template
// static_asserts only when actually instantiated.
template<DOperatingSystem OS>
struct disabled_attr_backend_selected
{
    static constexpr bool value = false;
};

// attr_populator (primary)
//   Reached only for selectors whose backend was NOT enabled for this build.
// Instantiating it is a hard error with remediation guidance.
template<DOperatingSystem OS>
struct attr_populator
{
    D_STATIC_ASSERT(
        (disabled_attr_backend_selected<OS>::value),
        "file_attributes: the requested operating_system backend is not "
        "enabled for this build. It is foreign to the current target and "
        "hidden by default. Opt in before including file_attributes.hpp by "
        "defining the matching D_CFG_FILESYS_ALLOW_* flag (per-OS, OS-group, "
        "or the master D_CFG_FILESYS_ALLOW_FOREIGN). See cfg_filesys.h.");

    using type = DNullAttrPopulator;
};

// `none` is always available: an explicit no-op populator.
template<>
struct attr_populator<DOperatingSystem::none>
{
    using type = DNullAttrPopulator;
};

// The Win32 and POSIX populators are real types only on their native host
// (they wrap host-only APIs). A selector is mapped to its real populator when
// (a) its backend is enabled AND (b) that populator's struct actually exists
// in this translation unit; otherwise the selector maps to DNullAttrPopulator
// so that naming an enabled-but- non-native backend still compiles into a
// no-op (matching the off-platform stub behavior of the file_tree scanners).

#if D_FILESYS_ENABLE_WINDOWS && defined(_WIN32)
    template<>
    struct attr_populator<DOperatingSystem::windows>
    {
        using type = DWin32AttrPopulator;
    };

    template<>
    struct attr_populator<DOperatingSystem::windows10>
    {
        using type = DWin32AttrPopulator;
    };

    template<>
    struct attr_populator<DOperatingSystem::windows11>
    {
        using type = DWin32AttrPopulator;
    };
#elif D_FILESYS_ENABLE_WINDOWS
    // enabled (cross-named) but not the native host: no Win32 API here.
    template<>
    struct attr_populator<DOperatingSystem::windows>
    {
        using type = DNullAttrPopulator;
    };

    template<>
    struct attr_populator<DOperatingSystem::windows10>
    {
        using type = DNullAttrPopulator;
    };

    template<>
    struct attr_populator<DOperatingSystem::windows11>
    {
        using type = DNullAttrPopulator;
    };
#endif

#if !defined(_WIN32)
    #if D_FILESYS_ENABLE_POSIX
        template<>
        struct attr_populator<DOperatingSystem::posix>
        {
            using type = DPosixAttrPopulator;
        };
    #endif
    #if D_FILESYS_ENABLE_BSD
        template<>
        struct attr_populator<DOperatingSystem::bsd>
        {
            using type = DPosixAttrPopulator;
        };
    #endif
    #if D_FILESYS_ENABLE_LINUX
        template<>
        struct attr_populator<DOperatingSystem::linux_generic>
        {
            using type = DPosixAttrPopulator;
        };
    #endif
    #if D_FILESYS_ENABLE_APPLE
        template<>
        struct attr_populator<DOperatingSystem::apple>
        {
            using type = DPosixAttrPopulator;
        };
    #endif
    #if D_FILESYS_ENABLE_IOS
        template<>
        struct attr_populator<DOperatingSystem::ios>
        {
            using type = DPosixAttrPopulator;
        };
    #endif
#else
    // On Windows, the posix-family selectors are foreign. If enabled
    // (cross-named) they map to the null populator; if not enabled they fall
    // through to the asserting primary template.
    #if D_FILESYS_ENABLE_POSIX
        template<>
        struct attr_populator<DOperatingSystem::posix>
        {
            using type = DNullAttrPopulator;
        };
    #endif
    #if D_FILESYS_ENABLE_BSD
        template<>
        struct attr_populator<DOperatingSystem::bsd>
        {
            using type = DNullAttrPopulator;
        };
    #endif
    #if D_FILESYS_ENABLE_LINUX
        template<>
        struct attr_populator<DOperatingSystem::linux_generic>
        {
            using type = DNullAttrPopulator;
        };
    #endif
    #if D_FILESYS_ENABLE_APPLE
        template<>
        struct attr_populator<DOperatingSystem::apple>
        {
            using type = DNullAttrPopulator;
        };
    #endif
    #if D_FILESYS_ENABLE_IOS
        template<>
        struct attr_populator<DOperatingSystem::ios>
        {
            using type = DNullAttrPopulator;
        };
    #endif
#endif

NS_INTERNAL

    // detected_attr_os
    //   resolves the native DOperatingSystem selector for this build, matching
    // the native backend cfg_filesys.h forced on.
    D_STATIC_CONSTEXPR DOperatingSystem detected_attr_os =
#if   D_FILESYS_NATIVE_WINDOWS
        DOperatingSystem::windows;
#elif D_FILESYS_NATIVE_IOS
        DOperatingSystem::ios;
#elif D_FILESYS_NATIVE_APPLE
        DOperatingSystem::apple;
#elif D_FILESYS_NATIVE_LINUX
        DOperatingSystem::linux_generic;
#elif D_FILESYS_NATIVE_BSD
        DOperatingSystem::bsd;
#elif D_FILESYS_NATIVE_POSIX
        DOperatingSystem::posix;
#else
        DOperatingSystem::none;
#endif

    // resolve_attr_os
    //   maps a selector onto its populator, routing automatic through the
    // detected native selector.
    template<DOperatingSystem OS>
    struct resolve_attr_os
    {
        using type = typename attr_populator<OS>::type;
    };

    // resolve_attr_os<DOperatingSystem::automatic>
    //   trait: the `DOperatingSystem::automatic` case; it maps to `typename
    // attr_populator<detected_attr_os>::type`.
    template<>
    struct resolve_attr_os<DOperatingSystem::automatic>
    {
        using type = typename attr_populator<detected_attr_os>::type;
    };

NS_END  // internal


//==============================================================================
// 14. file_attributes
//==============================================================================

// DFileAttributes
//   alias: the public, OS-parameterized attribute populator. Selects the
// populator backend named by OS (defaulting to the detected backend) and
// exposes DBasicFileAttributes' surface: populate() and the static
// detect_encoding()/detect_bom() helpers.
//
//   Naming a disabled foreign backend is a compile error; see cfg_filesys.h to
// opt in.
//
// Usage:
//   DFileAttributes<> fa; // detected backend
//   DFileMetadata m;
//   DFileAttributes<>::populate("/etc/hosts", m);
//
//   // explicit (requires opt-in if foreign):
//   DFileAttributes<DOperatingSystem::windows>::populate(p, m);
template<DOperatingSystem OS = DOperatingSystem::automatic>
using DFileAttributes =
    DBasicFileAttributes<
        typename internal::resolve_attr_os<OS>::type>;

// DFileAttributesDefault
//   type: the detected-backend populator under a plain non-template name.
using DFileAttributesDefault = DFileAttributes<DOperatingSystem::automatic>;

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_TREE_FILE_ATTRIBUTES_HPP
