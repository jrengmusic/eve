## index

+-------------------+----------------------------------------+
| alias             | symbol                                 |
+===================+========================================+
| @code             | ../../../jam/cast/code.cast            |
| @project-info     | ../project-info.md                     |
| @modules          | ../../../jam/user-modules-info.md      |
| @juce             | ../../../jam/cast/juce.cast            |
| @ProjectInfo      | ../Source/generated/ProjectInfo.h      |
| @cmake            | cmake.cast                             |
| @CMakeLists       | ../CMakeLists.txt                      |
| @semicolon        | ;                                      |
| @source           | ../../cast/source.cast                 |
| @identifiers      | ../../cast/identifiers.md              |
| @Identifiers      | ../Source/generated/Identifiers.h      |
| @binaryFiles      | files.md                               |
| @Files            | ../Source/generated/Files.h            |
| @GeneratedSource  | ../Source/generated/Generated.cpp      |
| @Generated        | ../Source/generated/Generated.h        |
+-------------------+----------------------------------------+

## headers

+---------------+------------------------------------------------------------------------------+-------------------------------------------+
| file          | brief                                                                        | description                               |
+===============+==============================================================================+===========================================+
| ProjectInfo.h | ```                                                                          | Product name, version, and source commit. |
|               | @file ProjectInfo.h                                                          |                                           |
|               | @brief Project metadata — the generated ProjectInfo namespace.               |                                           |
|               | ```                                                                          |                                           |
+---------------+------------------------------------------------------------------------------+-------------------------------------------+
| Identifiers.h | ```                                                                          | Every Id:: name.                          |
|               | @file Identifiers.h                                                          |                                           |
|               | @brief finder vocabulary.                                                    |                                           |
|               | ```                                                                          |                                           |
+---------------+------------------------------------------------------------------------------+-------------------------------------------+
| Files.h       | ```                                                                          | File names finder reads.                  |
|               | @file Files.h                                                                |                                           |
|               | @brief finder's own file names, referenced by the program.                   |                                           |
|               | ```                                                                          |                                           |
+---------------+------------------------------------------------------------------------------+-------------------------------------------+
| Generated.h   | ```                                                                          | Include umbrella for every generated      |
|               | @file Generated.h                                                            | header.                                   |
|               | @brief finder's generated-header umbrella — includes every generated header. |                                           |
|               | ```                                                                          |                                           |
+---------------+------------------------------------------------------------------------------+-------------------------------------------+

## output

+-----------------------------------------------+---------------------------+----------------------------------------------------------------+------------------+
| list                                          | separator                 | structure                                                      | file             |
+===============================================+===========================+================================================================+==================+
| - [list]: @project-info:cmake                 | - [list]: @semicolon      | @cmake:cmake                                                   | @CMakeLists      |
| - [list]: @project-info:project info          |                           |                                                                |                  |
| - [list]: @project-info:release:stage=        | - [list]: @semicolon      | - [list]: @cmake:mac                                           |                  |
| - [list]: @project-info:release:stage=linker  | - [list]: @semicolon      | - [list]: @cmake:mac                                           |                  |
| - [list]: @project-info:debug:stage=          | - [list]: @semicolon      | - [list]: @cmake:mac                                           |                  |
| - [list]: @project-info:release:stage=        | - [list]: @semicolon      | - [list]: @cmake:win                                           |                  |
| - [list]: @project-info:release:stage=linker  | - [list]: @semicolon      | - [list]: @cmake:win                                           |                  |
| - [list]: @project-info:debug:stage=          | - [list]: @semicolon      | - [list]: @cmake:win                                           |                  |
| - [list]: @project-info:release:stage=        | - [list]: @semicolon      | - [list]: @cmake:mac                                           |                  |
| - [list]: @project-info:release:stage=linker  | - [list]: @semicolon      | - [list]: @cmake:win                                           |                  |
| - [list]: @project-info:debug:stage=          | - [list]: @semicolon      | - [list]: @cmake:mac                                           |                  |
| - [list]: @project-info:user module           |                           | - [list]: @cmake:module                                        |                  |
| - [list]: @project-info:program user module   |                           | - [list]: @cmake:module                                        |                  |
| - [list]: @project-info:source glob           |                           | - [list]: @cmake:glob-pattern                                  |                  |
| - [list]: @project-info:macro                 |                           | - [list]: @cmake:value                                         |                  |
| - [list]: @project-info:include               |                           | - [list]: @cmake:value                                         |                  |
| - [list]: @project-info:program module        |                           | - [list]: @cmake:value                                         |                  |
| - [list]: @project-info:library               |                           | - [list]: @cmake:value                                         |                  |
| - [list]: @project-info:binary                |                           | - [list]: @cmake:value                                         |                  |
|                                               |                           | - install-directory: @cmake:install-directory                  |                  |
|                                               |                           | - install-copy: @cmake:install-copy                            |                  |
|                                               |                           | - install-rename: @cmake:install-rename                        |                  |
|                                               |                           | - patched-juce: @juce:patched-juce                             |                  |
| - [list]: @modules:patch                      |                           | - [list]: @juce:patch                                          |                  |
+-----------------------------------------------+---------------------------+----------------------------------------------------------------+------------------+
| > - [list]: @project-info:project info        |                           | @code:namespace                                                | @ProjectInfo     |
|                                               |                           | - macro: #pragma once                                          |                  |
|                                               |                           | - name: ProjectInfo                                            |                  |
|                                               |                           | - [description]: @headers:brief                                |                  |
|                                               |                           | > - [list]: @code:constant                                     |                  |
+-----------------------------------------------+---------------------------+----------------------------------------------------------------+------------------+
| - [list]: @identifiers:identifiers            |                           | @code:namespace                                                | @Identifiers     |
|                                               |                           | - macro: #pragma once                                          |                  |
|                                               |                           | - generated:                                                   |                  |
|                                               |                           | - name: Id                                                     |                  |
|                                               |                           | - [description]: @headers:brief                                |                  |
|                                               |                           | - [list]: @code:identifier                                     |                  |
+-----------------------------------------------+---------------------------+----------------------------------------------------------------+------------------+
| > - [list]: @identifiers:identifiers          |                           | @source:source                                                 | @GeneratedSource |
|                                               |                           | - file: Generated.h                                            |                  |
|                                               |                           |                                                                |                  |
|                                               |                           | @code:namespace                                                |                  |
|                                               |                           | - name: Id                                                     |                  |
|                                               |                           | > - [list]: @code:identifier-definition                        |                  |
+-----------------------------------------------+---------------------------+----------------------------------------------------------------+------------------+
| - [list]: @binaryFiles:files                  |                           | @code:namespace                                                | @GeneratedSource |
|                                               |                           | - name: files                                                  |                  |
|                                               |                           | - [list]: @code:identifier-definition                          |                  |
+-----------------------------------------------+---------------------------+----------------------------------------------------------------+------------------+
| - [list]: @binaryFiles:files                  |                           | @code:namespace                                                | @Files           |
|                                               |                           | - macro: #pragma once                                          |                  |
|                                               |                           | - name: files                                                  |                  |
|                                               |                           | - [description]: @headers:brief                                |                  |
|                                               |                           | - [list]: @code:identifier                                     |                  |
+-----------------------------------------------+---------------------------+----------------------------------------------------------------+------------------+

## output index

+---------------------------------------+-----------+-------------------------+------------+
| list                                  | separator | structure               | file       |
+=======================================+===========+=========================+============+
| - [list]: @headers:file=ProjectInfo.h |           | @code:line              | @Generated |
|                                       |           | - macro: #pragma once   |            |
|                                       |           |                         |            |
|                                       |           | - [list]: @code:include |            |
+---------------------------------------+-----------+-------------------------+------------+
| - [list]: @headers:file=Identifiers.h |           | @code:line              | @Generated |
|                                       |           | - macro: #pragma once   |            |
|                                       |           |                         |            |
|                                       |           | - [list]: @code:include |            |
+---------------------------------------+-----------+-------------------------+------------+
| - [list]: @headers:file=Files.h       |           | @code:line              | @Generated |
|                                       |           | - macro: #pragma once   |            |
|                                       |           |                         |            |
|                                       |           | - [list]: @code:include |            |
+---------------------------------------+-----------+-------------------------+------------+
