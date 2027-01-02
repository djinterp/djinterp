/*******************************************************************************
* djinterp [container]                                 file_attributes_codes.hpp
*
* The values of file_attributes.hpp's enums, as #defines: DFileEncoding,
* DFileAttrFlag, DFileDetail, DFileDetailGroup. Each value is defined and
* commented here and nowhere else: file_attributes.hpp's enums take their
* values from these names. This file includes nothing and defines nothing but
* these names, each ending in _V, so a program can take every value without the
* module, and any value works in #if.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/container/tree/file/file_attributes_codes.hpp"
*     if (value == D_FILE_ENCODING_UNKNOWN_V)
*         ...
*   or include file_attributes.hpp, which includes this file.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/container/tree/file/file_attributes_codes.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.31
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DFileEncoding
    -------------
    1.  D_FILE_ENCODING_UNKNOWN_V
    2.  D_FILE_ENCODING_UTF8_V
    3.  D_FILE_ENCODING_UTF8_BOM_V
    4.  D_FILE_ENCODING_UTF16_LE_V
    5.  D_FILE_ENCODING_UTF16_BE_V
    6.  D_FILE_ENCODING_UTF32_LE_V
    7.  D_FILE_ENCODING_UTF32_BE_V
    8.  D_FILE_ENCODING_ASCII_V
    9.  D_FILE_ENCODING_LATIN1_V
    10. D_FILE_ENCODING_WINDOWS_1252_V
    11. D_FILE_ENCODING_SHIFT_JIS_V
    12. D_FILE_ENCODING_EUC_JP_V
    13. D_FILE_ENCODING_GB2312_V
    14. D_FILE_ENCODING_BIG5_V
    15. D_FILE_ENCODING_EUC_KR_V
    16. D_FILE_ENCODING_BINARY_V
2.  DFileAttrFlag
    -------------
    1.  D_FILE_ATTR_READONLY_V
    2.  D_FILE_ATTR_HIDDEN_V
    3.  D_FILE_ATTR_SYSTEM_V
    4.  D_FILE_ATTR_DIRECTORY_V
    5.  D_FILE_ATTR_ARCHIVE_V
    6.  D_FILE_ATTR_DEVICE_V
    7.  D_FILE_ATTR_NORMAL_V
    8.  D_FILE_ATTR_TEMPORARY_V
    9.  D_FILE_ATTR_SPARSE_V
    10. D_FILE_ATTR_REPARSE_POINT_V
    11. D_FILE_ATTR_COMPRESSED_V
    12. D_FILE_ATTR_OFFLINE_V
    13. D_FILE_ATTR_NOT_INDEXED_V
    14. D_FILE_ATTR_ENCRYPTED_V
    15. D_FILE_ATTR_SETUID_V
    16. D_FILE_ATTR_SETGID_V
    17. D_FILE_ATTR_STICKY_V
    18. D_FILE_ATTR_SYMLINK_V
    19. D_FILE_ATTR_PIPE_V
    20. D_FILE_ATTR_SOCKET_V
    21. D_FILE_ATTR_EXECUTABLE_V
    22. D_FILE_ATTR_HAS_XATTR_V
    23. D_FILE_ATTR_NONE_V
3.  DFileDetail
    -----------
    1.  D_FILE_DETAIL_NAME_V
    2.  D_FILE_DETAIL_SIZE_V
    3.  D_FILE_DETAIL_TYPE_V
    4.  D_FILE_DETAIL_DATE_MODIFIED_V
    5.  D_FILE_DETAIL_DATE_CREATED_V
    6.  D_FILE_DETAIL_DATE_ACCESSED_V
    7.  D_FILE_DETAIL_ATTRIBUTES_V
    8.  D_FILE_DETAIL_OWNER_V
    9.  D_FILE_DETAIL_COMPUTER_V
    10. D_FILE_DETAIL_NUMBER_V
    11. D_FILE_DETAIL_FOLDER_PATH_V
    12. D_FILE_DETAIL_FOLDER_NAME_V
    13. D_FILE_DETAIL_FILE_EXTENSION_V
    14. D_FILE_DETAIL_FILENAME_V
    15. D_FILE_DETAIL_CONTENT_STATUS_V
    16. D_FILE_DETAIL_PERCEIVED_TYPE_V
    17. D_FILE_DETAIL_KIND_V
    18. D_FILE_DETAIL_TITLE_V
    19. D_FILE_DETAIL_SUBJECT_V
    20. D_FILE_DETAIL_CATEGORIES_V
    21. D_FILE_DETAIL_TAGS_V
    22. D_FILE_DETAIL_COMMENTS_V
    23. D_FILE_DETAIL_AUTHORS_V
    24. D_FILE_DETAIL_LAST_SAVED_BY_V
    25. D_FILE_DETAIL_REVISION_NUMBER_V
    26. D_FILE_DETAIL_CONTENT_CREATED_V
    27. D_FILE_DETAIL_DATE_LAST_SAVED_V
    28. D_FILE_DETAIL_PROGRAM_NAME_V
    29. D_FILE_DETAIL_PAGES_V
    30. D_FILE_DETAIL_WORD_COUNT_V
    31. D_FILE_DETAIL_LINE_COUNT_V
    32. D_FILE_DETAIL_TOTAL_EDITING_TIME_V
    33. D_FILE_DETAIL_TEMPLATE_V
    34. D_FILE_DETAIL_DIMENSIONS_V
    35. D_FILE_DETAIL_WIDTH_V
    36. D_FILE_DETAIL_HEIGHT_V
    37. D_FILE_DETAIL_HORIZONTAL_RESOLUTION_V
    38. D_FILE_DETAIL_VERTICAL_RESOLUTION_V
    39. D_FILE_DETAIL_BIT_DEPTH_V
    40. D_FILE_DETAIL_CAMERA_MAKER_V
    41. D_FILE_DETAIL_CAMERA_MODEL_V
    42. D_FILE_DETAIL_DATE_TAKEN_V
    43. D_FILE_DETAIL_EXPOSURE_TIME_V
    44. D_FILE_DETAIL_F_STOP_V
    45. D_FILE_DETAIL_FLASH_MODE_V
    46. D_FILE_DETAIL_FOCAL_LENGTH_V
    47. D_FILE_DETAIL_FOCAL_LENGTH_35MM_V
    48. D_FILE_DETAIL_ISO_SPEED_V
    49. D_FILE_DETAIL_METERING_MODE_V
    50. D_FILE_DETAIL_ORIENTATION_V
    51. D_FILE_DETAIL_WHITE_BALANCE_V
    52. D_FILE_DETAIL_EXPOSURE_BIAS_V
    53. D_FILE_DETAIL_EXPOSURE_PROGRAM_V
    54. D_FILE_DETAIL_LENS_MAKER_V
    55. D_FILE_DETAIL_LENS_MODEL_V
    56. D_FILE_DETAIL_SUBJECT_DISTANCE_V
    57. D_FILE_DETAIL_LIGHT_SOURCE_V
    58. D_FILE_DETAIL_MAX_APERTURE_V
    59. D_FILE_DETAIL_ALBUM_V
    60. D_FILE_DETAIL_ALBUM_ARTIST_V
    61. D_FILE_DETAIL_ALBUM_ID_V
    62. D_FILE_DETAIL_CONTRIBUTING_ARTISTS_V
    63. D_FILE_DETAIL_GENRE_V
    64. D_FILE_DETAIL_TRACK_NUMBER_V
    65. D_FILE_DETAIL_DISC_NUMBER_V
    66. D_FILE_DETAIL_YEAR_V
    67. D_FILE_DETAIL_DURATION_V
    68. D_FILE_DETAIL_BIT_RATE_V
    69. D_FILE_DETAIL_SAMPLE_RATE_V
    70. D_FILE_DETAIL_SAMPLE_SIZE_V
    71. D_FILE_DETAIL_CHANNEL_COUNT_V
    72. D_FILE_DETAIL_BEATS_PER_MINUTE_V
    73. D_FILE_DETAIL_COMPOSERS_V
    74. D_FILE_DETAIL_CONDUCTORS_V
    75. D_FILE_DETAIL_INITIAL_KEY_V
    76. D_FILE_DETAIL_LYRICS_V
    77. D_FILE_DETAIL_MOOD_V
    78. D_FILE_DETAIL_PUBLISHER_V
    79. D_FILE_DETAIL_SUBTITLE_V
    80. D_FILE_DETAIL_AUDIO_COMPRESSION_V
    81. D_FILE_DETAIL_IS_PROTECTED_V
    82. D_FILE_DETAIL_ENCODED_BY_V
    83. D_FILE_DETAIL_FRAME_WIDTH_V
    84. D_FILE_DETAIL_FRAME_HEIGHT_V
    85. D_FILE_DETAIL_FRAME_RATE_V
    86. D_FILE_DETAIL_TOTAL_BITRATE_V
    87. D_FILE_DETAIL_VIDEO_COMPRESSION_V
    88. D_FILE_DETAIL_DATA_RATE_V
    89. D_FILE_DETAIL_DIRECTOR_V
    90. D_FILE_DETAIL_PRODUCER_V
    91. D_FILE_DETAIL_WRITER_V
    92. D_FILE_DETAIL_ACCOUNT_NAME_V
    93. D_FILE_DETAIL_ANNIVERSARY_V
    94. D_FILE_DETAIL_ASSISTANT_NAME_V
    95. D_FILE_DETAIL_ASSISTANT_PHONE_V
    96. D_FILE_DETAIL_BIRTHDAY_V
    97. D_FILE_DETAIL_BUSINESS_ADDRESS_V
    98. D_FILE_DETAIL_BUSINESS_PHONE_V
    99. D_FILE_DETAIL_CALL_NUMBER_V
    100. D_FILE_DETAIL_CAR_PHONE_V
    101. D_FILE_DETAIL_CITY_V
    102. D_FILE_DETAIL_COMPANY_V
    103. D_FILE_DETAIL_COUNTRY_V
    104. D_FILE_DETAIL_DEPARTMENT_V
    105. D_FILE_DETAIL_EMAIL_ADDRESS_V
    106. D_FILE_DETAIL_FIRST_NAME_V
    107. D_FILE_DETAIL_FULL_NAME_V
    108. D_FILE_DETAIL_GENDER_V
    109. D_FILE_DETAIL_HOME_ADDRESS_V
    110. D_FILE_DETAIL_HOME_PHONE_V
    111. D_FILE_DETAIL_IM_ADDRESS_V
    112. D_FILE_DETAIL_JOB_TITLE_V
    113. D_FILE_DETAIL_LAST_NAME_V
    114. D_FILE_DETAIL_MAILING_ADDRESS_V
    115. D_FILE_DETAIL_MIDDLE_NAME_V
    116. D_FILE_DETAIL_MOBILE_PHONE_V
    117. D_FILE_DETAIL_NICKNAME_V
    118. D_FILE_DETAIL_OFFICE_LOCATION_V
    119. D_FILE_DETAIL_PAGER_V
    120. D_FILE_DETAIL_PO_BOX_V
    121. D_FILE_DETAIL_POSTAL_CODE_V
    122. D_FILE_DETAIL_STATE_PROVINCE_V
    123. D_FILE_DETAIL_SUFFIX_V
    124. D_FILE_DETAIL_WEB_PAGE_V
    125. D_FILE_DETAIL_ATTACHMENTS_V
    126. D_FILE_DETAIL_BCC_ADDRESS_V
    127. D_FILE_DETAIL_CC_ADDRESS_V
    128. D_FILE_DETAIL_CONVERSATION_ID_V
    129. D_FILE_DETAIL_DATE_RECEIVED_V
    130. D_FILE_DETAIL_DATE_SENT_V
    131. D_FILE_DETAIL_FLAG_STATUS_V
    132. D_FILE_DETAIL_FROM_ADDRESS_V
    133. D_FILE_DETAIL_HAS_ATTACHMENTS_V
    134. D_FILE_DETAIL_IMPORTANCE_V
    135. D_FILE_DETAIL_IS_READ_V
    136. D_FILE_DETAIL_TO_ADDRESS_V
    137. D_FILE_DETAIL_GPS_LATITUDE_V
    138. D_FILE_DETAIL_GPS_LONGITUDE_V
    139. D_FILE_DETAIL_GPS_ALTITUDE_V
    140. D_FILE_DETAIL_FILE_VERSION_V
    141. D_FILE_DETAIL_PRODUCT_NAME_V
    142. D_FILE_DETAIL_PRODUCT_VERSION_V
    143. D_FILE_DETAIL_FILE_DESCRIPTION_V
    144. D_FILE_DETAIL_COPYRIGHT_V
    145. D_FILE_DETAIL_COMPANY_NAME_V
    146. D_FILE_DETAIL_LANGUAGE_V
    147. D_FILE_DETAIL_LINK_TARGET_V
    148. D_FILE_DETAIL_NONE_V
4.  DFileDetailGroup
    ----------------
    1.  D_FILE_DETAIL_GROUP_CORE_V
    2.  D_FILE_DETAIL_GROUP_DOCUMENT_V
    3.  D_FILE_DETAIL_GROUP_IMAGE_V
    4.  D_FILE_DETAIL_GROUP_AUDIO_V
    5.  D_FILE_DETAIL_GROUP_VIDEO_V
    6.  D_FILE_DETAIL_GROUP_CONTACT_V
    7.  D_FILE_DETAIL_GROUP_EMAIL_V
    8.  D_FILE_DETAIL_GROUP_GPS_V
    9.  D_FILE_DETAIL_GROUP_VERSION_V
    10. D_FILE_DETAIL_GROUP_UNKNOWN_V
*/

#ifndef DJINTERP_CONTAINER_TREE_FILE_ATTRIBUTES_CODES_HPP
#define DJINTERP_CONTAINER_TREE_FILE_ATTRIBUTES_CODES_HPP 1


//==============================================================================
// 1.  DFileEncoding
//==============================================================================
// DFileEncoding's values (file_attributes.hpp, 2).

// 1.1
// D_FILE_ENCODING_UNKNOWN_V
//   value: no encoding was recognized.
#define D_FILE_ENCODING_UNKNOWN_V       0

// 1.2
// D_FILE_ENCODING_UTF8_V
//   value: UTF-8, with no byte order mark.
#define D_FILE_ENCODING_UTF8_V          1

// 1.3
// D_FILE_ENCODING_UTF8_BOM_V
//   value: UTF-8, with a byte order mark.
#define D_FILE_ENCODING_UTF8_BOM_V      2

// 1.4
// D_FILE_ENCODING_UTF16_LE_V
//   value: UTF-16, little-endian.
#define D_FILE_ENCODING_UTF16_LE_V      3

// 1.5
// D_FILE_ENCODING_UTF16_BE_V
//   value: UTF-16, big-endian.
#define D_FILE_ENCODING_UTF16_BE_V      4

// 1.6
// D_FILE_ENCODING_UTF32_LE_V
//   value: UTF-32, little-endian.
#define D_FILE_ENCODING_UTF32_LE_V      5

// 1.7
// D_FILE_ENCODING_UTF32_BE_V
//   value: UTF-32, big-endian.
#define D_FILE_ENCODING_UTF32_BE_V      6

// 1.8
// D_FILE_ENCODING_ASCII_V
//   value: US-ASCII.
#define D_FILE_ENCODING_ASCII_V         10

// 1.9
// D_FILE_ENCODING_LATIN1_V
//   value: ISO 8859-1.
#define D_FILE_ENCODING_LATIN1_V        11

// 1.10
// D_FILE_ENCODING_WINDOWS_1252_V
//   value: Windows-1252.
#define D_FILE_ENCODING_WINDOWS_1252_V  12

// 1.11
// D_FILE_ENCODING_SHIFT_JIS_V
//   value: Shift JIS.
#define D_FILE_ENCODING_SHIFT_JIS_V     20

// 1.12
// D_FILE_ENCODING_EUC_JP_V
//   value: EUC-JP.
#define D_FILE_ENCODING_EUC_JP_V        21

// 1.13
// D_FILE_ENCODING_GB2312_V
//   value: GB 2312.
#define D_FILE_ENCODING_GB2312_V        22

// 1.14
// D_FILE_ENCODING_BIG5_V
//   value: Big5.
#define D_FILE_ENCODING_BIG5_V          23

// 1.15
// D_FILE_ENCODING_EUC_KR_V
//   value: EUC-KR.
#define D_FILE_ENCODING_EUC_KR_V        24

// 1.16
// D_FILE_ENCODING_BINARY_V
//   value: not text.
#define D_FILE_ENCODING_BINARY_V        255


//==============================================================================
// 2.  DFileAttrFlag
//==============================================================================
// DFileAttrFlag's values (file_attributes.hpp, 4).

// 2.1
// D_FILE_ATTR_READONLY_V
//   value: the file is read-only: NTFS's FILE_ATTRIBUTE_READONLY; no S_IWUSR
// under POSIX.
#define D_FILE_ATTR_READONLY_V       0x00000001

// 2.2
// D_FILE_ATTR_HIDDEN_V
//   value: the file is hidden: FILE_ATTRIBUTE_HIDDEN; a name that starts with
// '.' under POSIX.
#define D_FILE_ATTR_HIDDEN_V         0x00000002

// 2.3
// D_FILE_ATTR_SYSTEM_V
//   value: a system file: FILE_ATTRIBUTE_SYSTEM; never set under POSIX.
#define D_FILE_ATTR_SYSTEM_V         0x00000004

// 2.4
// D_FILE_ATTR_DIRECTORY_V
//   value: a directory: FILE_ATTRIBUTE_DIRECTORY; S_ISDIR under POSIX.
#define D_FILE_ATTR_DIRECTORY_V      0x00000010

// 2.5
// D_FILE_ATTR_ARCHIVE_V
//   value: the file changed since its last backup: FILE_ATTRIBUTE_ARCHIVE;
// never set under POSIX.
#define D_FILE_ATTR_ARCHIVE_V        0x00000020

// 2.6
// D_FILE_ATTR_DEVICE_V
//   value: a device: FILE_ATTRIBUTE_DEVICE, which NTFS keeps to itself;
// S_ISBLK or S_ISCHR under POSIX.
#define D_FILE_ATTR_DEVICE_V         0x00000040

// 2.7
// D_FILE_ATTR_NORMAL_V
//   value: no other attribute is set: FILE_ATTRIBUTE_NORMAL.
#define D_FILE_ATTR_NORMAL_V         0x00000080

// 2.8
// D_FILE_ATTR_TEMPORARY_V
//   value: temporary storage: FILE_ATTRIBUTE_TEMPORARY.
#define D_FILE_ATTR_TEMPORARY_V      0x00000100

// 2.9
// D_FILE_ATTR_SPARSE_V
//   value: a sparse file: FILE_ATTRIBUTE_SPARSE_FILE.
#define D_FILE_ATTR_SPARSE_V         0x00000200

// 2.10
// D_FILE_ATTR_REPARSE_POINT_V
//   value: a reparse point, as a symlink or a junction is:
// FILE_ATTRIBUTE_REPARSE_POINT; S_ISLNK under POSIX.
#define D_FILE_ATTR_REPARSE_POINT_V  0x00000400

// 2.11
// D_FILE_ATTR_COMPRESSED_V
//   value: a compressed file or directory: FILE_ATTRIBUTE_COMPRESSED.
#define D_FILE_ATTR_COMPRESSED_V     0x00000800

// 2.12
// D_FILE_ATTR_OFFLINE_V
//   value: the file's data is not at hand at once: FILE_ATTRIBUTE_OFFLINE.
#define D_FILE_ATTR_OFFLINE_V        0x00001000

// 2.13
// D_FILE_ATTR_NOT_INDEXED_V
//   value: the content indexer passes it by:
// FILE_ATTRIBUTE_NOT_CONTENT_INDEXED.
#define D_FILE_ATTR_NOT_INDEXED_V    0x00002000

// 2.14
// D_FILE_ATTR_ENCRYPTED_V
//   value: an encrypted file (EFS): FILE_ATTRIBUTE_ENCRYPTED.
#define D_FILE_ATTR_ENCRYPTED_V      0x00004000

// 2.15
// D_FILE_ATTR_SETUID_V
//   value: the set-user-ID bit is set: S_ISUID.
#define D_FILE_ATTR_SETUID_V         0x00010000

// 2.16
// D_FILE_ATTR_SETGID_V
//   value: the set-group-ID bit is set: S_ISGID.
#define D_FILE_ATTR_SETGID_V         0x00020000

// 2.17
// D_FILE_ATTR_STICKY_V
//   value: the sticky bit is set: S_ISVTX.
#define D_FILE_ATTR_STICKY_V         0x00040000

// 2.18
// D_FILE_ATTR_SYMLINK_V
//   value: a symbolic link: S_ISLNK; under Windows a reparse point, whose flag
// is set too.
#define D_FILE_ATTR_SYMLINK_V        0x00080000

// 2.19
// D_FILE_ATTR_PIPE_V
//   value: a named pipe: S_ISFIFO.
#define D_FILE_ATTR_PIPE_V           0x00100000

// 2.20
// D_FILE_ATTR_SOCKET_V
//   value: a Unix domain socket: S_ISSOCK.
#define D_FILE_ATTR_SOCKET_V         0x00200000

// 2.21
// D_FILE_ATTR_EXECUTABLE_V
//   value: the file can be run: S_IXUSR, S_IXGRP or S_IXOTH; under Windows as
// its extension says.
#define D_FILE_ATTR_EXECUTABLE_V     0x01000000

// 2.22
// D_FILE_ATTR_HAS_XATTR_V
//   value: the file has extended attributes, as listxattr says; under Windows,
// alternate data streams.
#define D_FILE_ATTR_HAS_XATTR_V      0x02000000

// 2.23
// D_FILE_ATTR_NONE_V
//   value: no flag is set.
#define D_FILE_ATTR_NONE_V           0x00000000


//==============================================================================
// 3.  DFileDetail
//==============================================================================
// DFileDetail's values (file_attributes.hpp, 5).

// 3.1
// D_FILE_DETAIL_NAME_V
//   value: the column Name.
#define D_FILE_DETAIL_NAME_V                   0x0001

// 3.2
// D_FILE_DETAIL_SIZE_V
//   value: the column Size.
#define D_FILE_DETAIL_SIZE_V                   0x0002

// 3.3
// D_FILE_DETAIL_TYPE_V
//   value: the column Type.
#define D_FILE_DETAIL_TYPE_V                   0x0003

// 3.4
// D_FILE_DETAIL_DATE_MODIFIED_V
//   value: the column Date modified.
#define D_FILE_DETAIL_DATE_MODIFIED_V          0x0004

// 3.5
// D_FILE_DETAIL_DATE_CREATED_V
//   value: the column Date created.
#define D_FILE_DETAIL_DATE_CREATED_V           0x0005

// 3.6
// D_FILE_DETAIL_DATE_ACCESSED_V
//   value: the column Date accessed.
#define D_FILE_DETAIL_DATE_ACCESSED_V          0x0006

// 3.7
// D_FILE_DETAIL_ATTRIBUTES_V
//   value: the column Attributes.
#define D_FILE_DETAIL_ATTRIBUTES_V             0x0007

// 3.8
// D_FILE_DETAIL_OWNER_V
//   value: the column Owner.
#define D_FILE_DETAIL_OWNER_V                  0x0008

// 3.9
// D_FILE_DETAIL_COMPUTER_V
//   value: the column Computer.
#define D_FILE_DETAIL_COMPUTER_V               0x0009

// 3.10
// D_FILE_DETAIL_NUMBER_V
//   value: the column "#".
#define D_FILE_DETAIL_NUMBER_V                 0x000A

// 3.11
// D_FILE_DETAIL_FOLDER_PATH_V
//   value: the column Folder path.
#define D_FILE_DETAIL_FOLDER_PATH_V            0x000B

// 3.12
// D_FILE_DETAIL_FOLDER_NAME_V
//   value: the column Folder name.
#define D_FILE_DETAIL_FOLDER_NAME_V            0x000C

// 3.13
// D_FILE_DETAIL_FILE_EXTENSION_V
//   value: the column File extension.
#define D_FILE_DETAIL_FILE_EXTENSION_V         0x000D

// 3.14
// D_FILE_DETAIL_FILENAME_V
//   value: the column Filename.
#define D_FILE_DETAIL_FILENAME_V               0x000E

// 3.15
// D_FILE_DETAIL_CONTENT_STATUS_V
//   value: the column Content status.
#define D_FILE_DETAIL_CONTENT_STATUS_V         0x000F

// 3.16
// D_FILE_DETAIL_PERCEIVED_TYPE_V
//   value: the column Perceived type.
#define D_FILE_DETAIL_PERCEIVED_TYPE_V         0x0010

// 3.17
// D_FILE_DETAIL_KIND_V
//   value: the column Kind.
#define D_FILE_DETAIL_KIND_V                   0x0011

// 3.18
// D_FILE_DETAIL_TITLE_V
//   value: the column Title.
#define D_FILE_DETAIL_TITLE_V                  0x0100

// 3.19
// D_FILE_DETAIL_SUBJECT_V
//   value: the column Subject.
#define D_FILE_DETAIL_SUBJECT_V                0x0101

// 3.20
// D_FILE_DETAIL_CATEGORIES_V
//   value: the column Categories.
#define D_FILE_DETAIL_CATEGORIES_V             0x0102

// 3.21
// D_FILE_DETAIL_TAGS_V
//   value: the column Tags, its keywords.
#define D_FILE_DETAIL_TAGS_V                   0x0103

// 3.22
// D_FILE_DETAIL_COMMENTS_V
//   value: the column Comments.
#define D_FILE_DETAIL_COMMENTS_V               0x0104

// 3.23
// D_FILE_DETAIL_AUTHORS_V
//   value: the column Authors.
#define D_FILE_DETAIL_AUTHORS_V                0x0105

// 3.24
// D_FILE_DETAIL_LAST_SAVED_BY_V
//   value: the column Last saved by.
#define D_FILE_DETAIL_LAST_SAVED_BY_V          0x0106

// 3.25
// D_FILE_DETAIL_REVISION_NUMBER_V
//   value: the column Revision number.
#define D_FILE_DETAIL_REVISION_NUMBER_V        0x0107

// 3.26
// D_FILE_DETAIL_CONTENT_CREATED_V
//   value: the column Content created.
#define D_FILE_DETAIL_CONTENT_CREATED_V        0x0108

// 3.27
// D_FILE_DETAIL_DATE_LAST_SAVED_V
//   value: the column Date last saved.
#define D_FILE_DETAIL_DATE_LAST_SAVED_V        0x0109

// 3.28
// D_FILE_DETAIL_PROGRAM_NAME_V
//   value: the column Program name.
#define D_FILE_DETAIL_PROGRAM_NAME_V           0x010A

// 3.29
// D_FILE_DETAIL_PAGES_V
//   value: the column Pages.
#define D_FILE_DETAIL_PAGES_V                  0x010B

// 3.30
// D_FILE_DETAIL_WORD_COUNT_V
//   value: the column Word count.
#define D_FILE_DETAIL_WORD_COUNT_V             0x010C

// 3.31
// D_FILE_DETAIL_LINE_COUNT_V
//   value: the column Line count.
#define D_FILE_DETAIL_LINE_COUNT_V             0x010D

// 3.32
// D_FILE_DETAIL_TOTAL_EDITING_TIME_V
//   value: the column Total editing time.
#define D_FILE_DETAIL_TOTAL_EDITING_TIME_V     0x010E

// 3.33
// D_FILE_DETAIL_TEMPLATE_V
//   value: the column Template.
#define D_FILE_DETAIL_TEMPLATE_V               0x010F

// 3.34
// D_FILE_DETAIL_DIMENSIONS_V
//   value: the column Dimensions.
#define D_FILE_DETAIL_DIMENSIONS_V             0x0200

// 3.35
// D_FILE_DETAIL_WIDTH_V
//   value: the column Width.
#define D_FILE_DETAIL_WIDTH_V                  0x0201

// 3.36
// D_FILE_DETAIL_HEIGHT_V
//   value: the column Height.
#define D_FILE_DETAIL_HEIGHT_V                 0x0202

// 3.37
// D_FILE_DETAIL_HORIZONTAL_RESOLUTION_V
//   value: the column Horizontal resolution.
#define D_FILE_DETAIL_HORIZONTAL_RESOLUTION_V  0x0203

// 3.38
// D_FILE_DETAIL_VERTICAL_RESOLUTION_V
//   value: the column Vertical resolution.
#define D_FILE_DETAIL_VERTICAL_RESOLUTION_V    0x0204

// 3.39
// D_FILE_DETAIL_BIT_DEPTH_V
//   value: the column Bit depth.
#define D_FILE_DETAIL_BIT_DEPTH_V              0x0205

// 3.40
// D_FILE_DETAIL_CAMERA_MAKER_V
//   value: the column Camera maker.
#define D_FILE_DETAIL_CAMERA_MAKER_V           0x0206

// 3.41
// D_FILE_DETAIL_CAMERA_MODEL_V
//   value: the column Camera model.
#define D_FILE_DETAIL_CAMERA_MODEL_V           0x0207

// 3.42
// D_FILE_DETAIL_DATE_TAKEN_V
//   value: the column Date taken.
#define D_FILE_DETAIL_DATE_TAKEN_V             0x0208

// 3.43
// D_FILE_DETAIL_EXPOSURE_TIME_V
//   value: the column Exposure time.
#define D_FILE_DETAIL_EXPOSURE_TIME_V          0x0209

// 3.44
// D_FILE_DETAIL_F_STOP_V
//   value: the column F-stop.
#define D_FILE_DETAIL_F_STOP_V                 0x020A

// 3.45
// D_FILE_DETAIL_FLASH_MODE_V
//   value: the column Flash mode.
#define D_FILE_DETAIL_FLASH_MODE_V             0x020B

// 3.46
// D_FILE_DETAIL_FOCAL_LENGTH_V
//   value: the column Focal length.
#define D_FILE_DETAIL_FOCAL_LENGTH_V           0x020C

// 3.47
// D_FILE_DETAIL_FOCAL_LENGTH_35MM_V
//   value: the column 35mm focal length.
#define D_FILE_DETAIL_FOCAL_LENGTH_35MM_V      0x020D

// 3.48
// D_FILE_DETAIL_ISO_SPEED_V
//   value: the column ISO speed.
#define D_FILE_DETAIL_ISO_SPEED_V              0x020E

// 3.49
// D_FILE_DETAIL_METERING_MODE_V
//   value: the column Metering mode.
#define D_FILE_DETAIL_METERING_MODE_V          0x020F

// 3.50
// D_FILE_DETAIL_ORIENTATION_V
//   value: the column Orientation.
#define D_FILE_DETAIL_ORIENTATION_V            0x0210

// 3.51
// D_FILE_DETAIL_WHITE_BALANCE_V
//   value: the column White balance.
#define D_FILE_DETAIL_WHITE_BALANCE_V          0x0211

// 3.52
// D_FILE_DETAIL_EXPOSURE_BIAS_V
//   value: the column Exposure bias.
#define D_FILE_DETAIL_EXPOSURE_BIAS_V          0x0212

// 3.53
// D_FILE_DETAIL_EXPOSURE_PROGRAM_V
//   value: the column Exposure program.
#define D_FILE_DETAIL_EXPOSURE_PROGRAM_V       0x0213

// 3.54
// D_FILE_DETAIL_LENS_MAKER_V
//   value: the column Lens maker.
#define D_FILE_DETAIL_LENS_MAKER_V             0x0214

// 3.55
// D_FILE_DETAIL_LENS_MODEL_V
//   value: the column Lens model.
#define D_FILE_DETAIL_LENS_MODEL_V             0x0215

// 3.56
// D_FILE_DETAIL_SUBJECT_DISTANCE_V
//   value: the column Subject distance.
#define D_FILE_DETAIL_SUBJECT_DISTANCE_V       0x0216

// 3.57
// D_FILE_DETAIL_LIGHT_SOURCE_V
//   value: the column Light source.
#define D_FILE_DETAIL_LIGHT_SOURCE_V           0x0217

// 3.58
// D_FILE_DETAIL_MAX_APERTURE_V
//   value: the column Max aperture.
#define D_FILE_DETAIL_MAX_APERTURE_V           0x0218

// 3.59
// D_FILE_DETAIL_ALBUM_V
//   value: the column Album.
#define D_FILE_DETAIL_ALBUM_V                  0x0300

// 3.60
// D_FILE_DETAIL_ALBUM_ARTIST_V
//   value: the column Album artist.
#define D_FILE_DETAIL_ALBUM_ARTIST_V           0x0301

// 3.61
// D_FILE_DETAIL_ALBUM_ID_V
//   value: the column Album ID.
#define D_FILE_DETAIL_ALBUM_ID_V               0x0302

// 3.62
// D_FILE_DETAIL_CONTRIBUTING_ARTISTS_V
//   value: the column Contributing artists.
#define D_FILE_DETAIL_CONTRIBUTING_ARTISTS_V   0x0303

// 3.63
// D_FILE_DETAIL_GENRE_V
//   value: the column Genre.
#define D_FILE_DETAIL_GENRE_V                  0x0304

// 3.64
// D_FILE_DETAIL_TRACK_NUMBER_V
//   value: the column Track number.
#define D_FILE_DETAIL_TRACK_NUMBER_V           0x0305

// 3.65
// D_FILE_DETAIL_DISC_NUMBER_V
//   value: the column Disc number.
#define D_FILE_DETAIL_DISC_NUMBER_V            0x0306

// 3.66
// D_FILE_DETAIL_YEAR_V
//   value: the column Year.
#define D_FILE_DETAIL_YEAR_V                   0x0307

// 3.67
// D_FILE_DETAIL_DURATION_V
//   value: the column Duration.
#define D_FILE_DETAIL_DURATION_V               0x0308

// 3.68
// D_FILE_DETAIL_BIT_RATE_V
//   value: the column Bit rate.
#define D_FILE_DETAIL_BIT_RATE_V               0x0309

// 3.69
// D_FILE_DETAIL_SAMPLE_RATE_V
//   value: the column Sample rate.
#define D_FILE_DETAIL_SAMPLE_RATE_V            0x030A

// 3.70
// D_FILE_DETAIL_SAMPLE_SIZE_V
//   value: the column Sample size.
#define D_FILE_DETAIL_SAMPLE_SIZE_V            0x030B

// 3.71
// D_FILE_DETAIL_CHANNEL_COUNT_V
//   value: the column Channel count.
#define D_FILE_DETAIL_CHANNEL_COUNT_V          0x030C

// 3.72
// D_FILE_DETAIL_BEATS_PER_MINUTE_V
//   value: the column Beats per minute.
#define D_FILE_DETAIL_BEATS_PER_MINUTE_V       0x030D

// 3.73
// D_FILE_DETAIL_COMPOSERS_V
//   value: the column Composers.
#define D_FILE_DETAIL_COMPOSERS_V              0x030E

// 3.74
// D_FILE_DETAIL_CONDUCTORS_V
//   value: the column Conductors.
#define D_FILE_DETAIL_CONDUCTORS_V             0x030F

// 3.75
// D_FILE_DETAIL_INITIAL_KEY_V
//   value: the column Initial key.
#define D_FILE_DETAIL_INITIAL_KEY_V            0x0310

// 3.76
// D_FILE_DETAIL_LYRICS_V
//   value: the column Lyrics.
#define D_FILE_DETAIL_LYRICS_V                 0x0311

// 3.77
// D_FILE_DETAIL_MOOD_V
//   value: the column Mood.
#define D_FILE_DETAIL_MOOD_V                   0x0312

// 3.78
// D_FILE_DETAIL_PUBLISHER_V
//   value: the column Publisher.
#define D_FILE_DETAIL_PUBLISHER_V              0x0313

// 3.79
// D_FILE_DETAIL_SUBTITLE_V
//   value: the column Subtitle.
#define D_FILE_DETAIL_SUBTITLE_V               0x0314

// 3.80
// D_FILE_DETAIL_AUDIO_COMPRESSION_V
//   value: the column Audio compression.
#define D_FILE_DETAIL_AUDIO_COMPRESSION_V      0x0315

// 3.81
// D_FILE_DETAIL_IS_PROTECTED_V
//   value: the column Is protected.
#define D_FILE_DETAIL_IS_PROTECTED_V           0x0316

// 3.82
// D_FILE_DETAIL_ENCODED_BY_V
//   value: the column Encoded by.
#define D_FILE_DETAIL_ENCODED_BY_V             0x0317

// 3.83
// D_FILE_DETAIL_FRAME_WIDTH_V
//   value: the column Frame width.
#define D_FILE_DETAIL_FRAME_WIDTH_V            0x0400

// 3.84
// D_FILE_DETAIL_FRAME_HEIGHT_V
//   value: the column Frame height.
#define D_FILE_DETAIL_FRAME_HEIGHT_V           0x0401

// 3.85
// D_FILE_DETAIL_FRAME_RATE_V
//   value: the column Frame rate.
#define D_FILE_DETAIL_FRAME_RATE_V             0x0402

// 3.86
// D_FILE_DETAIL_TOTAL_BITRATE_V
//   value: the column Total bitrate.
#define D_FILE_DETAIL_TOTAL_BITRATE_V          0x0403

// 3.87
// D_FILE_DETAIL_VIDEO_COMPRESSION_V
//   value: the column Video compression.
#define D_FILE_DETAIL_VIDEO_COMPRESSION_V      0x0404

// 3.88
// D_FILE_DETAIL_DATA_RATE_V
//   value: the column Data rate.
#define D_FILE_DETAIL_DATA_RATE_V              0x0405

// 3.89
// D_FILE_DETAIL_DIRECTOR_V
//   value: the column Director.
#define D_FILE_DETAIL_DIRECTOR_V               0x0406

// 3.90
// D_FILE_DETAIL_PRODUCER_V
//   value: the column Producer.
#define D_FILE_DETAIL_PRODUCER_V               0x0407

// 3.91
// D_FILE_DETAIL_WRITER_V
//   value: the column Writer.
#define D_FILE_DETAIL_WRITER_V                 0x0408

// 3.92
// D_FILE_DETAIL_ACCOUNT_NAME_V
//   value: the column Account name.
#define D_FILE_DETAIL_ACCOUNT_NAME_V           0x0500

// 3.93
// D_FILE_DETAIL_ANNIVERSARY_V
//   value: the column Anniversary.
#define D_FILE_DETAIL_ANNIVERSARY_V            0x0501

// 3.94
// D_FILE_DETAIL_ASSISTANT_NAME_V
//   value: the column Assistant name.
#define D_FILE_DETAIL_ASSISTANT_NAME_V         0x0502

// 3.95
// D_FILE_DETAIL_ASSISTANT_PHONE_V
//   value: the column Assistant phone.
#define D_FILE_DETAIL_ASSISTANT_PHONE_V        0x0503

// 3.96
// D_FILE_DETAIL_BIRTHDAY_V
//   value: the column Birthday.
#define D_FILE_DETAIL_BIRTHDAY_V               0x0504

// 3.97
// D_FILE_DETAIL_BUSINESS_ADDRESS_V
//   value: the column Business address.
#define D_FILE_DETAIL_BUSINESS_ADDRESS_V       0x0505

// 3.98
// D_FILE_DETAIL_BUSINESS_PHONE_V
//   value: the column Business phone.
#define D_FILE_DETAIL_BUSINESS_PHONE_V         0x0506

// 3.99
// D_FILE_DETAIL_CALL_NUMBER_V
//   value: the column Call number.
#define D_FILE_DETAIL_CALL_NUMBER_V            0x0507

// 3.100
// D_FILE_DETAIL_CAR_PHONE_V
//   value: the column Car phone.
#define D_FILE_DETAIL_CAR_PHONE_V              0x0508

// 3.101
// D_FILE_DETAIL_CITY_V
//   value: the column City.
#define D_FILE_DETAIL_CITY_V                   0x0509

// 3.102
// D_FILE_DETAIL_COMPANY_V
//   value: the column Company.
#define D_FILE_DETAIL_COMPANY_V                0x050A

// 3.103
// D_FILE_DETAIL_COUNTRY_V
//   value: the column Country.
#define D_FILE_DETAIL_COUNTRY_V                0x050B

// 3.104
// D_FILE_DETAIL_DEPARTMENT_V
//   value: the column Department.
#define D_FILE_DETAIL_DEPARTMENT_V             0x050C

// 3.105
// D_FILE_DETAIL_EMAIL_ADDRESS_V
//   value: the column Email address.
#define D_FILE_DETAIL_EMAIL_ADDRESS_V          0x050D

// 3.106
// D_FILE_DETAIL_FIRST_NAME_V
//   value: the column First name.
#define D_FILE_DETAIL_FIRST_NAME_V             0x050E

// 3.107
// D_FILE_DETAIL_FULL_NAME_V
//   value: the column Full name.
#define D_FILE_DETAIL_FULL_NAME_V              0x050F

// 3.108
// D_FILE_DETAIL_GENDER_V
//   value: the column Gender.
#define D_FILE_DETAIL_GENDER_V                 0x0510

// 3.109
// D_FILE_DETAIL_HOME_ADDRESS_V
//   value: the column Home address.
#define D_FILE_DETAIL_HOME_ADDRESS_V           0x0511

// 3.110
// D_FILE_DETAIL_HOME_PHONE_V
//   value: the column Home phone.
#define D_FILE_DETAIL_HOME_PHONE_V             0x0512

// 3.111
// D_FILE_DETAIL_IM_ADDRESS_V
//   value: the column IM address.
#define D_FILE_DETAIL_IM_ADDRESS_V             0x0513

// 3.112
// D_FILE_DETAIL_JOB_TITLE_V
//   value: the column Job title.
#define D_FILE_DETAIL_JOB_TITLE_V              0x0514

// 3.113
// D_FILE_DETAIL_LAST_NAME_V
//   value: the column Last name.
#define D_FILE_DETAIL_LAST_NAME_V              0x0515

// 3.114
// D_FILE_DETAIL_MAILING_ADDRESS_V
//   value: the column Mailing address.
#define D_FILE_DETAIL_MAILING_ADDRESS_V        0x0516

// 3.115
// D_FILE_DETAIL_MIDDLE_NAME_V
//   value: the column Middle name.
#define D_FILE_DETAIL_MIDDLE_NAME_V            0x0517

// 3.116
// D_FILE_DETAIL_MOBILE_PHONE_V
//   value: the column Mobile phone.
#define D_FILE_DETAIL_MOBILE_PHONE_V           0x0518

// 3.117
// D_FILE_DETAIL_NICKNAME_V
//   value: the column Nickname.
#define D_FILE_DETAIL_NICKNAME_V               0x0519

// 3.118
// D_FILE_DETAIL_OFFICE_LOCATION_V
//   value: the column Office location.
#define D_FILE_DETAIL_OFFICE_LOCATION_V        0x051A

// 3.119
// D_FILE_DETAIL_PAGER_V
//   value: the column Pager.
#define D_FILE_DETAIL_PAGER_V                  0x051B

// 3.120
// D_FILE_DETAIL_PO_BOX_V
//   value: the column P.O. box.
#define D_FILE_DETAIL_PO_BOX_V                 0x051C

// 3.121
// D_FILE_DETAIL_POSTAL_CODE_V
//   value: the column Postal code.
#define D_FILE_DETAIL_POSTAL_CODE_V            0x051D

// 3.122
// D_FILE_DETAIL_STATE_PROVINCE_V
//   value: the column State or province.
#define D_FILE_DETAIL_STATE_PROVINCE_V         0x051E

// 3.123
// D_FILE_DETAIL_SUFFIX_V
//   value: the column Suffix.
#define D_FILE_DETAIL_SUFFIX_V                 0x051F

// 3.124
// D_FILE_DETAIL_WEB_PAGE_V
//   value: the column Web page.
#define D_FILE_DETAIL_WEB_PAGE_V               0x0520

// 3.125
// D_FILE_DETAIL_ATTACHMENTS_V
//   value: the column Attachments.
#define D_FILE_DETAIL_ATTACHMENTS_V            0x0600

// 3.126
// D_FILE_DETAIL_BCC_ADDRESS_V
//   value: the column Bcc address.
#define D_FILE_DETAIL_BCC_ADDRESS_V            0x0601

// 3.127
// D_FILE_DETAIL_CC_ADDRESS_V
//   value: the column Cc address.
#define D_FILE_DETAIL_CC_ADDRESS_V             0x0602

// 3.128
// D_FILE_DETAIL_CONVERSATION_ID_V
//   value: the column Conversation ID.
#define D_FILE_DETAIL_CONVERSATION_ID_V        0x0603

// 3.129
// D_FILE_DETAIL_DATE_RECEIVED_V
//   value: the column Date received.
#define D_FILE_DETAIL_DATE_RECEIVED_V          0x0604

// 3.130
// D_FILE_DETAIL_DATE_SENT_V
//   value: the column Date sent.
#define D_FILE_DETAIL_DATE_SENT_V              0x0605

// 3.131
// D_FILE_DETAIL_FLAG_STATUS_V
//   value: the column Flag status.
#define D_FILE_DETAIL_FLAG_STATUS_V            0x0606

// 3.132
// D_FILE_DETAIL_FROM_ADDRESS_V
//   value: the column From address.
#define D_FILE_DETAIL_FROM_ADDRESS_V           0x0607

// 3.133
// D_FILE_DETAIL_HAS_ATTACHMENTS_V
//   value: the column Has attachments.
#define D_FILE_DETAIL_HAS_ATTACHMENTS_V        0x0608

// 3.134
// D_FILE_DETAIL_IMPORTANCE_V
//   value: the column Importance.
#define D_FILE_DETAIL_IMPORTANCE_V             0x0609

// 3.135
// D_FILE_DETAIL_IS_READ_V
//   value: the column Is read.
#define D_FILE_DETAIL_IS_READ_V                0x060A

// 3.136
// D_FILE_DETAIL_TO_ADDRESS_V
//   value: the column To address.
#define D_FILE_DETAIL_TO_ADDRESS_V             0x060B

// 3.137
// D_FILE_DETAIL_GPS_LATITUDE_V
//   value: the column GPS latitude.
#define D_FILE_DETAIL_GPS_LATITUDE_V           0x0700

// 3.138
// D_FILE_DETAIL_GPS_LONGITUDE_V
//   value: the column GPS longitude.
#define D_FILE_DETAIL_GPS_LONGITUDE_V          0x0701

// 3.139
// D_FILE_DETAIL_GPS_ALTITUDE_V
//   value: the column GPS altitude.
#define D_FILE_DETAIL_GPS_ALTITUDE_V           0x0702

// 3.140
// D_FILE_DETAIL_FILE_VERSION_V
//   value: the column File version.
#define D_FILE_DETAIL_FILE_VERSION_V           0x0800

// 3.141
// D_FILE_DETAIL_PRODUCT_NAME_V
//   value: the column Product name.
#define D_FILE_DETAIL_PRODUCT_NAME_V           0x0801

// 3.142
// D_FILE_DETAIL_PRODUCT_VERSION_V
//   value: the column Product version.
#define D_FILE_DETAIL_PRODUCT_VERSION_V        0x0802

// 3.143
// D_FILE_DETAIL_FILE_DESCRIPTION_V
//   value: the column File description.
#define D_FILE_DETAIL_FILE_DESCRIPTION_V       0x0803

// 3.144
// D_FILE_DETAIL_COPYRIGHT_V
//   value: the column Copyright.
#define D_FILE_DETAIL_COPYRIGHT_V              0x0804

// 3.145
// D_FILE_DETAIL_COMPANY_NAME_V
//   value: the column Company name.
#define D_FILE_DETAIL_COMPANY_NAME_V           0x0805

// 3.146
// D_FILE_DETAIL_LANGUAGE_V
//   value: the column Language.
#define D_FILE_DETAIL_LANGUAGE_V               0x0806

// 3.147
// D_FILE_DETAIL_LINK_TARGET_V
//   value: the column Link target.
#define D_FILE_DETAIL_LINK_TARGET_V            0x0807

// 3.148
// D_FILE_DETAIL_NONE_V
//   value: no detail.
#define D_FILE_DETAIL_NONE_V                   0x0000


//==============================================================================
// 4.  DFileDetailGroup
//==============================================================================
// DFileDetailGroup's values (file_attributes.hpp, 6).

// 4.1
// D_FILE_DETAIL_GROUP_CORE_V
//   value: the file itself.
#define D_FILE_DETAIL_GROUP_CORE_V      0x00

// 4.2
// D_FILE_DETAIL_GROUP_DOCUMENT_V
//   value: a document.
#define D_FILE_DETAIL_GROUP_DOCUMENT_V  0x01

// 4.3
// D_FILE_DETAIL_GROUP_IMAGE_V
//   value: a picture.
#define D_FILE_DETAIL_GROUP_IMAGE_V     0x02

// 4.4
// D_FILE_DETAIL_GROUP_AUDIO_V
//   value: music and sound.
#define D_FILE_DETAIL_GROUP_AUDIO_V     0x03

// 4.5
// D_FILE_DETAIL_GROUP_VIDEO_V
//   value: moving pictures.
#define D_FILE_DETAIL_GROUP_VIDEO_V     0x04

// 4.6
// D_FILE_DETAIL_GROUP_CONTACT_V
//   value: a person or a firm.
#define D_FILE_DETAIL_GROUP_CONTACT_V   0x05

// 4.7
// D_FILE_DETAIL_GROUP_EMAIL_V
//   value: a message.
#define D_FILE_DETAIL_GROUP_EMAIL_V     0x06

// 4.8
// D_FILE_DETAIL_GROUP_GPS_V
//   value: a place.
#define D_FILE_DETAIL_GROUP_GPS_V       0x07

// 4.9
// D_FILE_DETAIL_GROUP_VERSION_V
//   value: a program's version.
#define D_FILE_DETAIL_GROUP_VERSION_V   0x08

// 4.10
// D_FILE_DETAIL_GROUP_UNKNOWN_V
//   value: a high byte that names no group.
#define D_FILE_DETAIL_GROUP_UNKNOWN_V   0xFF


#endif  // DJINTERP_CONTAINER_TREE_FILE_ATTRIBUTES_CODES_HPP
