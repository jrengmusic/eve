## index

+----------------------+----------------------------------------+----------+
| alias                | symbol                                 | format   |
+======================+========================================+==========+
| @code                | ../../jam/cast/code.cast               |          |
| @source              | source.cast                            |          |
| @cmake               | cmake.cast                             |          |
| @project-info        | ../project-info.md                     |          |
| @profile-info        | ../profile-info.md                     |          |
| @modules             | ../../jam/modules.md                   |          |
| @jam                 | ../../jam/cast/jam.cast                |          |
| @signing             | signing.md                             |          |
| @sign                | signing.cast                           |          |
| @Entitlements        | ../entitlements.plist                  |          |
| @ProjectInfo         | ../Source/generated/ProjectInfo.h      |          |
| @CMakeLists          | ../CMakeLists.txt                      |          |
| @CygwinPtyBundle     | ../cygwinPtyBundle.cmake               |          |
| @space               | U+0020                                 | fromUTF8 |
| @semicolon           | ;                                      |          |
| @files               | files.md                               |          |
| @identifiers         | identifiers.md                         |          |
| @Files               | ../Source/generated/Files.h            |          |
| @FilesSource         | ../Source/generated/Files.cpp          |          |
| @Identifiers         | ../Source/generated/Identifiers.h      |          |
| @IdentifiersSource   | ../Source/generated/Identifiers.cpp    |          |
| @Generated           | ../Source/generated/Generated.h        |          |
| @bimapIdentifier     | jam::Bimap<int, jam::Identifier>       |          |
| @PluginMetadata      | ../Source/generated/PluginMetadata.cpp |          |
| @ModuleInfo          | ../moduleinfo.json                     |          |
| @AUInfoPlist         | ../AU-Info.plist                       |          |
| @PluginInfoPlist     | ../Plugin-Info.plist                   |          |
| @StandaloneInfoPlist | ../Standalone-Info.plist               |          |
| @VersionResource     | ../EVE.rc                              |          |
+----------------------+----------------------------------------+----------+

## headers

+---------------+------------------------------------------------------------------------+-------------+
| file          | brief                                                                  | description |
+===============+========================================================================+=============+
| ProjectInfo.h | ```                                                                    |             |
|               | @file ProjectInfo.h                                                    |             |
|               | @brief Project metadata — the generated ProjectInfo namespace.         |             |
|               | ```                                                                    |             |
+---------------+------------------------------------------------------------------------+-------------+
| Files.h       | ```                                                                    |             |
|               | @file Files.h                                                          |             |
|               | @brief Product asset file names.                                       |             |
|               | ```                                                                    |             |
+---------------+------------------------------------------------------------------------+-------------+
| Identifiers.h | ```                                                                    |             |
|               | @file Identifiers.h                                                    |             |
|               | @brief Product identifier vocabulary.                                  |             |
|               | ```                                                                    |             |
+---------------+------------------------------------------------------------------------+-------------+
| Generated.h   | ```                                                                    |             |
|               | @file Generated.h                                                      |             |
|               | @brief Generated-header umbrella — re-exports every generated concern. |             |
|               | ```                                                                    |             |
+---------------+------------------------------------------------------------------------+-------------+

## output

+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| list                                                         | separator                 | structure                                            | file                 |
+==============================================================+===========================+======================================================+======================+
| > - [list]: @project-info:project info                       |                           | @code:namespace                                      | @ProjectInfo         |
|                                                              |                           | - macro: #pragma once                                |                      |
|                                                              |                           | - name: ProjectInfo                                  |                      |
|                                                              |                           | - [description]: @headers:brief                      |                      |
|                                                              |                           | > - [list]: @code:constant                           |                      |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| - [list]: @project-info:cmake                                | - [list]:                 | @cmake:cmake                                         | @CMakeLists          |
| - [list]: @project-info:project info                         |                           |                                                      |                      |
| - [list]: @modules:framework                                 |                           |                                                      |                      |
| - [list]: @project-info:standalone property list             |                           |                                                      |                      |
| - [list]: @project-info:source                               |                           |                                                      |                      |
| > - [list]: @project-info:cmake                              |                           |                                                      |                      |
| > - [list]: @project-info:standalone property list           |                           |                                                      |                      |
| - [list]: @project-info:plugin format                        | - [list]: @space          | - [list]: @cmake:value                               |                      |
| - [list]: @project-info:plugin format:installer=yes          | - [list]: @space          | - [list]: @cmake:value                               |                      |
| - [list]: @project-info:compile option:configuration=all     | - [list]: @semicolon      | - [list]: @cmake:mac                                 |                      |
| - [list]: @project-info:compile option:configuration=Release | - [list]: @semicolon      | - [list]: @cmake:mac                                 |                      |
| - [list]: @project-info:link option:configuration=Release    | - [list]: @semicolon      | - [list]: @cmake:mac                                 |                      |
| - [list]: @project-info:compile option:configuration=Debug   | - [list]: @semicolon      | - [list]: @cmake:mac                                 |                      |
| - [list]: @project-info:compile option:configuration=all     | - [list]: @semicolon      | - [list]: @cmake:win                                 |                      |
| - [list]: @project-info:compile option:configuration=Release | - [list]: @semicolon      | - [list]: @cmake:win                                 |                      |
| - [list]: @project-info:link option:configuration=Release    | - [list]: @semicolon      | - [list]: @cmake:win                                 |                      |
| - [list]: @project-info:compile option:configuration=Debug   | - [list]: @semicolon      | - [list]: @cmake:win                                 |                      |
| - [list]: @project-info:modules                              |                           | - [list]: @jam:module                                |                      |
| - [list]: @project-info:modules                              |                           | - [list]: @jam:module-link                           |                      |
| > - [list]: @project-info:source                             |                           | > - [list]: @cmake:entry                             |                      |
| - [list]: @modules:source flag                               |                           | - [list]: @jam:source-flag                           |                      |
| > - [list]: @project-info:macro                              |                           | > - [list]: @cmake:entry                             |                      |
| > - [list]: @project-info:include                            |                           | > - [list]: @cmake:entry                             |                      |
| - [list]: @project-info:modules                              |                           | - [list]: @cmake:link                                |                      |
| > - [list]: @project-info:standalone source                  |                           | > - [list]: @cmake:entry                             |                      |
| > - [list]: @project-info:layout glob                        |                           | > - [list]: @cmake:entry                             |                      |
| - [list]: @project-info:pack                                 |                           | - [list]: @cmake:pack-value                          |                      |
| - [list]: @project-info:plugin format                        |                           | - [list]: @cmake:format-directory                    |                      |
| - [list]: @signing:signing                                   |                           | - [list]: @sign:signing-value                        |                      |
|                                                              |                           | - xattr: @sign:xattr                                 |                      |
|                                                              |                           | - codesign: @sign:codesign                           |                      |
|                                                              |                           | - verify: @sign:verify                               |                      |
|                                                              |                           | - wraptool: @sign:wraptool                           |                      |
|                                                              |                           | - wraptool-win: @sign:wraptool-win                   |                      |
|                                                              |                           | - signtool-win: @sign:signtool-win                   |                      |
|                                                              |                           | - install-directory: @cmake:install-directory        |                      |
|                                                              |                           | - install-copy: @cmake:install-copy                  |                      |
|                                                              |                           | - install-copy-win: @cmake:install-copy-win          |                      |
|                                                              |                           | - install-file-win: @cmake:install-file-win          |                      |
|                                                              |                           | - module-libraries: @jam:module-libraries            |                      |
| - [list]: @modules:library                                   |                           | - [list]: @jam:module-library                        |                      |
|                                                              |                           | - plugin-shared: @jam:plugin-shared                  |                      |
|                                                              |                           | - app-header: @jam:framework-header                  |                      |
|                                                              |                           | - target: ${PROJECT_NAME}                            |                      |
| - [list]: @project-info:modules                              |                           | - [list]: @cmake:link                                |                      |
|                                                              |                           | - plugin: @jam:plugin                                |                      |
| - [list]: @project-info:plugin target                        |                           | - [list]: @cmake:value                               |                      |
|                                                              |                           | > @jam:bundle                                        |                      |
|                                                              |                           | > - target: ${CAST_PLUGIN_TARGET}                    |                      |
|                                                              |                           | > - plistFile: ${CAST_FORMAT_PLIST_${CAST_FORMAT}}   |                      |
|                                                              |                           | > - CFBundlePackageType: ${CAST_PLUGIN_PACKAGE_TYPE} |                      |
| - [list]: @project-info:icons                                |                           | - [list]: @cmake:value                               |                      |
|                                                              |                           | - standalone-header: @jam:framework-header           |                      |
|                                                              |                           | - target: ${PROJECT_NAME}_Standalone                 |                      |
| - [list]: @project-info:modules                              |                           | - [list]: @cmake:link                                |                      |
|                                                              |                           | - vulkan-sdk: @jam:vulkan-sdk                        |                      |
|                                                              |                           | - target: ${PROJECT_NAME}                            |                      |
|                                                              |                           | - visibility: PUBLIC                                 |                      |
|                                                              |                           | - vulkan-shaders: @jam:vulkan-shaders                |                      |
|                                                              |                           | - doxygen: @jam:doxygen                              |                      |
|                                                              |                           | - app-binary: @jam:binary-data                       |                      |
|                                                              |                           | - target: ${PROJECT_NAME}_BinaryData                 |                      |
|                                                              |                           | - namespace: BinaryData                              |                      |
|                                                              |                           | - header: BinaryData.h                               |                      |
| > - [list]: @project-info:app binary                         |                           | > - [list]: @cmake:value                             |                      |
| > - [list]: @project-info:app binary                         |                           | > - [list]: @cmake:value                             |                      |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| - [list]: @project-info:cmake                                |                           | @cmake:cygwin-pty-bundle                             | @CygwinPtyBundle     |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| > - [list]: @signing:entitlement                             |                           | @code:[xml]entitlements                              | @Entitlements        |
|                                                              |                           | > - [list]: @code:entitlement                        |                      |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| > - [list]: @files:files                                     | - [list]: @code:linebreak | @code:line                                           | @Files               |
|                                                              |                           | - macro: #pragma once                                |                      |
|                                                              |                           |                                                      |                      |
|                                                              |                           | @code:namespace                                      |                      |
|                                                              |                           | - name: files                                        |                      |
|                                                              |                           | > - [list]: @code:identifier                         |                      |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| > - [list]: @files:files                                     | - [list]: @code:linebreak | @source:source                                       | @FilesSource         |
|                                                              |                           | - file: Files.h                                      |                      |
|                                                              |                           |                                                      |                      |
|                                                              |                           | @code:namespace                                      |                      |
|                                                              |                           | - name: files                                        |                      |
|                                                              |                           | > - [list]: @code:identifier-definition              |                      |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| - [list]: @identifiers:identifiers                           |                           | @code:namespace                                      | @Identifiers         |
|                                                              |                           | - macro: #pragma once                                |                      |
|                                                              |                           | - generated:                                         |                      |
|                                                              |                           | - name: Id                                           |                      |
|                                                              |                           | - [description]: @headers:brief                      |                      |
|                                                              |                           | - [list]: @code:identifier                           |                      |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| > > > - [list]: @identifiers:CommandId                       | - [list]: @code:linebreak | @code:namespace                                      | @Identifiers         |
|                                                              |                           | - name: map                                          |                      |
| > > - [list]: @identifiers:CommandId                         |                           |                                                      |                      |
|                                                              |                           | @code:bimap                                          |                      |
|                                                              |                           | - name: CommandId                                    |                      |
|                                                              |                           | - [description]: Command-id to command-name map.     |                      |
|                                                              |                           | - base: @bimapIdentifier                             |                      |
|                                                              |                           | - keyType: int                                       |                      |
|                                                              |                           | - valueType: jam::Identifier                         |                      |
|                                                              |                           | > > > - [list]: @code:identifier-entry               |                      |
|                                                              |                           | > > - [list]: @code:enum-entry                       |                      |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| > - [list]: @identifiers:identifiers                         |                           | @source:source                                       | @IdentifiersSource   |
|                                                              |                           | - file: Identifiers.h                                |                      |
|                                                              |                           |                                                      |                      |
|                                                              |                           | @code:namespace                                      |                      |
|                                                              |                           | - name: Id                                           |                      |
|                                                              |                           | > - [list]: @code:identifier-definition              |                      |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| - [list]: @project-info:plugin                               |                           | @code:plugin-metadata                                | @PluginMetadata      |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| - [list]: @project-info:vst3 info                            |                           | @code:vst3-module-info                               | @ModuleInfo          |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| - [list]: @project-info:au components                        |                           | @code:[xml]property-list                             | @AUInfoPlist         |
|                                                              |                           | - [list]: @code:property                             |                      |
| - [list]: @project-info:property list:type=string            |                           | - [list]: @code:entitlement                          |                      |
|                                                              |                           | - documentTypes: @code:au-components                 |                      |
| - [list]: @project-info:property list:type=bool              |                           |                                                      |                      |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| - [list]: @project-info:property list:type=string            |                           | @code:[xml]property-list                             | @PluginInfoPlist     |
|                                                              |                           | - [list]: @code:property                             |                      |
| - [list]: @project-info:property list:type=bool              |                           | - [list]: @code:entitlement                          |                      |
|                                                              |                           | - documentTypes:                                     |                      |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| - [list]: @project-info:standalone property list:type=string |                           | @code:[xml]property-list                             | @StandaloneInfoPlist |
|                                                              |                           | - [list]: @code:property                             |                      |
| - [list]: @project-info:standalone property list:type=bool   |                           | - [list]: @code:entitlement                          |                      |
|                                                              |                           | - documentTypes:                                     |                      |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+
| - [list]: @project-info:cmake                                |                           | @code:version-resource                               | @VersionResource     |
| - [list]: @project-info:version resource                     |                           | - [list]: @code:version-value                        |                      |
|                                                              |                           | - iconResource: @code:icon-resource                  |                      |
+--------------------------------------------------------------+---------------------------+------------------------------------------------------+----------------------+

## output index

+----------------------+-----------+-----------------------------------+------------+
| list                 | separator | structure                         | file       |
+======================+===========+===================================+============+
| - [list]: @headers   |           | @code:struct                      | @Generated |
|                      |           | - macro: #pragma once             |            |
| > - [list]: instance |           | - name: Generated                 |            |
|                      |           | - [description]: @headers:brief   |            |
|                      |           | - [list]: @code:include           |            |
|                      |           | > - [list]: @code:shared-instance |            |
+----------------------+-----------+-----------------------------------+------------+
