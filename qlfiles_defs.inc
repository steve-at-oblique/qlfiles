;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_defs.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Shared SMSQ/E definitions and application storage layout.
;==============================================================================

; SMSQ/E traps and QDOS return values.
SMS_INFO        equ     $00                     ; MT.INF on QDOS
SMS_CRJB        equ     $01                     ; trap #1
SMS_FRJB        equ     $05                     ; trap #1
SMS_ACJB        equ     $0a
SMS_HDOP        equ     $11
SMS_ACHP        equ     $18
SMS_RCHP        equ     $19
SMS_XTOP        equ     $25
SMS_UTHG        equ     $28
SMS_FTHG        equ     $29
IOA_OPEN        equ     $01                     ; trap #2
IOA_CLOS        equ     $02
IOA_DELF        equ     $04
IOB_FLIN        equ     $02                     ; trap #3
IOB_FMUL        equ     $03
IOB_SMUL        equ     $07
IOW_DEFW        equ     $0d
IOW_SPOS        equ     $10
IOW_SPIX        equ     $17                     ; position text in pixels
IOW_CLR         equ     $20
IOW_SPAP        equ     $27
IOW_SSTR        equ     $28
IOW_SINK        equ     $29
IOW_SOVA        equ     $2c
IOW_CSIZ        equ     $2d
IOW_BLOK        equ     $2e
IOF_FLUSH       equ     $41
IOF_MINF        equ     $45                     ; FS.MDINF on QDOS
IOF_SHDR        equ     $46
IOF_RHDR        equ     $47
IOF_LOAD        equ     $48
IOF_RNAM        equ     $4a
IOF_DATE        equ     $4c
IOF_MKDR        equ     $4d
IOF_VERS        equ     $4e
IOF_XINF        equ     $4f                     ; extended medium information
IOW_STRT        equ     $55
IOW_BLKT        equ     $5d
IOP_FLIM        equ     $6c
IOP_SVPW        equ     $6d                     ; save part of a window
IOP_RSPW        equ     $6e                     ; restore part of a window
IOP_SLNK        equ     $6f
IOP_PINF        equ     $70
IOP_RPTR        equ     $71
IOP_OUTL        equ     $7a

ERR_NC          equ     -1
ERR_IMEM        equ     -3
ERR_ORNG        equ     -4
ERR_FDNF        equ     -7
ERR_FEX         equ     -8
ERR_FDIU        equ     -9
ERR_EOF         equ     -10
ERR_INAM        equ     -12
ERR_TRNS        equ     -13
ERR_BPAR        equ     -15
ERR_FERR        equ     -16
ERR_NIMP        equ     -19
ERR_RDO         equ     -20
OPEN_SHARED     equ     1
OPEN_EXCLUSIVE  equ     0
OPEN_NEW        equ     2
OPEN_DIR        equ     4
JOB_CURRENT     equ     -1
JOB_NAME_MARKER equ     $4afb
IO_TIMEOUT      equ     50                      ; ticks without a complete read

; Application results outside the QDOS error range.
DELETE_NOT_EMPTY equ    $80000000
FAVORITE_CHANGED equ    $80000001
TRANSFER_SAME   equ     $80000002
TRANSFER_INSIDE equ     $80000003
TRANSFER_TYPE   equ     $80000004
TRANSFER_PROTECTED equ  $80000005
TRANSFER_HEADER equ     $80000006
TRANSFER_PATH_LIMIT equ $80000007
FILE_NOT_EXEC   equ     $80000008
RULE_CHANGED    equ     $80000009
CONFIG_INVALID  equ     $8000000a
TRANSFER_SKIPPED equ    1
TRANSFER_CANCEL equ     2

; Pointer record offsets and key codes (QPTR and SMSQ/E keys).
PP_CHID         equ     0                       ; long channel ID
PP_X            equ     6                       ; word pixel coordinates
PP_Y            equ     8
PP_KEY          equ     10                      ; byte key or mouse action
PP_PRESSED      equ     11                      ; byte currently held key
PP_SIZE         equ     24
PE_BUTTON       equ     $af                     ; keys_con pt_bpoll, raw mouse button
PT_STROKE       equ     1
PT_RELEASE      equ     4
PT_MOVE         equ     8
PT_OUTSIDE      equ     16
KEY_HIT         equ     1
KEY_DO          equ     2
KEY_ESCAPE      equ     27
KEY_ENTER       equ     10
KEY_CTRL_N      equ     14
KEY_BACKSPACE   equ     8
KEY_DELETE      equ     127
KEY_LEFT        equ     $c0
KEY_DELETE_LEFT equ     $c2
KEY_RIGHT       equ     $c8
KEY_DELETE_RIGHT equ    $ca
KEY_UP          equ     $d0
KEY_DOWN        equ     $d8
KEY_PAGE_UP     equ     $d1
KEY_PAGE_DOWN   equ     $d9
MOD_SHIFT       equ     0                       ; KEYROW 7 bit numbers
MOD_CTRL        equ     1

; Native names use at most 36 bytes after the device prefix. The extra byte
; in the path buffer is the trailing directory underscore used by OPEN_DIR.
NAME_MAX        equ     36
DEVICE_NAME_MAX equ     4
DEVICE_UNITS    equ     8
PATH_MAX        equ     DEVICE_NAME_MAX+2+NAME_MAX+1
PATH_SIZE       equ     2+PATH_MAX+1             ; aligned counted string
PARENT_MAX      equ     NAME_MAX/2              ; one letter plus '_' per level

; Standard directory stream record. Length includes the 64-byte header.
HDR_LENGTH      equ     0                       ; long disk length, zero if deleted
HDR_TYPE        equ     5                       ; byte QDOS type
HDR_DATA        equ     6                       ; long job data space
HDR_EXTRA       equ     10                      ; long type-specific data
HDR_PORTABLE    equ     14                      ; bytes accepted by IOF.SHDR
HDR_NAME_LEN    equ     14                      ; word, followed by name bytes
HDR_NAME        equ     16
HDR_DATE        equ     52                      ; long seconds since 1961-01-01
HDR_VERSION     equ     56
HDR_BACKUP      equ     60
HDR_SIZE        equ     64
TYPE_EXEC       equ     1
TYPE_DIR        equ     $ff
DIR_BUFFER_SIZE equ     8*HDR_SIZE

; IOF.XINF result in the directory buffer after the last record.
IOI_ALLC        equ     $1e                     ; word bytes per allocation unit
IOI_TOTL        equ     $20                     ; long allocation units on medium
IOI_FREE        equ     $24                     ; long available allocation units
SECTOR_BYTES    equ     512

; Status bar cycle order. The stored preference is independent of the
; effective unit chosen for a particular drive in automatic mode.
SPACE_SECTORS   equ     0
SPACE_KB        equ     1
SPACE_MB        equ     2
SPACE_GB        equ     3
SPACE_AUTO      equ     4

; The first four values also index the association default choices.
FILE_AUTO       equ     0
FILE_VIEW       equ     1
FILE_EDIT       equ     2
FILE_ASK        equ     3
FILE_RUN        equ     4
FILE_PARAMS     equ     5
FILE_INFO       equ     6
FILE_WITH       equ     7
FILE_CUT        equ     8
FILE_COPY       equ     9
FILE_RENAME     equ     10
FILE_DELETE     equ     11
FILE_SAVED      equ     12
FILE_OPEN       equ     15                      ; dynamic label supplied by file_menu_label
FILE_FI2        equ     16
FOLDER_OPEN     equ     13
FOLDER_FAVORITE equ     14

; Growable arrays. Each descriptor owns its allocation if VEC_DATA is nonzero.
; Capacity and count are unsigned words. Counts are widened before addition.
VEC_DATA        equ     0                       ; long pointer
VEC_COUNT       equ     4                       ; word initialized entries
VEC_CAP         equ     6                       ; word allocated entries
VEC_SIZE        equ     8
VEC_FIRST_CAP   equ     16
VEC_MAX_CAP     equ     $ffff
LIST_DIRS       equ     0                       ; directories before regular files
LIST_FILES      equ     VEC_SIZE
LIST_SIZE       equ     2*VEC_SIZE

ROW_BYTES       equ     0                       ; long payload length in bytes
ROW_DATE        equ     4                       ; long native update date, 0 absent
ROW_TYPE        equ     8                       ; byte native file type
ROW_NAME_LEN    equ     9                       ; byte leaf name length
ROW_NAME        equ     10                      ; leaf name bytes, case preserved
ROW_PICK        equ     ROW_NAME+NAME_MAX        ; long: 0 clear, positive selected, <0 delete error
ROW_SIZE        equ     ROW_PICK+4

DEV_NAME        equ     0                       ; counted full device name
DEV_ALIAS       equ     8                       ; word DEV slot, zero for direct
DEV_SIZE        equ     10

; Console rectangles are width, height, X, Y in pixels (all words).
RECT_W          equ     0
RECT_H          equ     2
RECT_X          equ     4
RECT_Y          equ     6
RECT_SIZE       equ     8
CHAR_W          equ     6
CHAR_H          equ     10
BACK_COL        equ     1
FORWARD_COL     equ     3
UP_COL          equ     5
LOCATION_COL    equ     8
LOCATION_ROW    equ     1
HEADER_ROW      equ     3
BODY_ROW        equ     HEADER_ROW+1
FAV_BODY_ROW    equ     HEADER_ROW+1
DEV_HEADING_ROW equ     5                       ; device heading when Favorites is empty
DEV_BODY_ROW    equ     DEV_HEADING_ROW+1
FOOTER_ROWS     equ     1
DATE_WIDTH      equ     10                      ; YYYY-MM-DD
TIMESTAMP_WIDTH equ     DATE_WIDTH+9            ; YYYY-MM-DD HH:MM:SS
CLOSE_WIDTH     equ     3
MIN_COLS        equ     54
MIN_ROWS        equ     14                      ; fits the Open With dialog
INSTANCE_TAG    equ     $0051464e               ; private EXEC command, NUL + QFN
INSTANCE_JOY    equ     $0051464a               ; NUL + QFJ, QDOS joystick child
INSTANCE_LEN    equ     4+RECT_SIZE             ; tag and launching window
DEFAULT_WIN_W   equ     640
DEFAULT_WIN_H   equ     480
DEFAULT_SIDE_W  equ     140
DEFAULT_SIZE_W  equ     90
TIMESTAMP_COL_W equ     (TIMESTAMP_WIDTH+1)*CHAR_W
COMPACT_SIDE_W  equ     96
COMPACT_SIZE_W  equ     84
NARROW_DATE_W   equ     76
OUTER_MARGIN    equ     8

STATUS_READY    equ     0
STATUS_LOADING  equ     1
STATUS_ERROR    equ     2
STATUS_SCAN_ERR equ     3
STATUS_PREF_ERR equ     4
STATUS_TRANSFER equ     5
STATUS_CHECK    equ     6                       ; transient discovery footer
SORT_NAME       equ     0
SORT_SIZE       equ     1
SORT_DATE       equ     2
DRAW_FIELD_BIT  equ     0                       ; edit field only, unless full paint is pending
DRAW_DIALOG_BIT equ     1                       ; dialog changes supersede a field edit
DRAW_MENU_BIT   equ     2                       ; old and new pointer rows
DRAW_DEVICES_BIT equ    3                       ; device rows, scrollbar and footer
DRAW_OPEN_BIT   equ     4                       ; first paint of a menu or dialog

; Zero-initialized job-local state addressed through A6. No retained system
; pointers. Paths are counted strings. Parent entries are byte lengths into
; the current full path. A6 remains the state base across application calls.
WIN_CHANNEL     equ     0                       ; long console channel ID
WIN_OPEN        equ     WIN_CHANNEL+4           ; byte channel ownership flag
DRAW_PENDING    equ     WIN_OPEN+1              ; byte: idle, partial paint bits or negative full
DRAW_ERROR      equ     DRAW_PENDING+1          ; long first repaint error
WIN_LIMITS      equ     DRAW_ERROR+4            ; RECT_SIZE
WIN_RECT        equ     WIN_LIMITS+RECT_SIZE    ; RECT_SIZE
WIN_COLS        equ     WIN_RECT+RECT_SIZE      ; word usable text columns
WIN_ROWS        equ     WIN_COLS+2              ; word usable text rows
VISIBLE_ROWS    equ     WIN_ROWS+2              ; word rows per pane
SIDE_ROWS       equ     VISIBLE_ROWS+2          ; word visible device rows
SIDE_WIDTH      equ     SIDE_ROWS+2             ; word sidebar width in pixels
NAME_COL        equ     SIDE_WIDTH+2            ; word Name column start
NAME_LIMIT      equ     NAME_COL+2              ; word Name text ends before this
SIZE_X          equ     NAME_LIMIT+2            ; word Size column X in pixels
SIZE_COL        equ     SIZE_X+2                ; word Size text ends before this
DATE_X          equ     SIZE_COL+2              ; word Modified column X in pixels
DATE_COL        equ     DATE_X+2                ; word Modified column start
POINTER         equ     DATE_COL+2              ; PP_SIZE
POINTER_POS     equ     POINTER+PP_SIZE         ; long absolute PE position
SCROLL_DRAG     equ     POINTER_POS+4           ; byte active scrollbar drag
DRAG_GRIP       equ     SCROLL_DRAG+1           ; byte rows from top of thumb
DEVICES         equ     DRAG_GRIP+1             ; VEC_SIZE
NEXT_DEVICES    equ     DEVICES+VEC_SIZE        ; VEC_SIZE, staging until refresh succeeds
SCAN_DRIVERS    equ     NEXT_DEVICES+VEC_SIZE   ; VEC_SIZE, snapshot used during refresh
DEVICE_FIRST    equ     SCAN_DRIVERS+VEC_SIZE   ; word first visible device
SCAN_DRIVER     equ     DEVICE_FIRST+2          ; word next driver to probe
SCAN_UNIT       equ     SCAN_DRIVER+2           ; word next unit (one based)
SCAN_ALIAS      equ     SCAN_UNIT+2             ; word DEV driver index plus one
PROBE_CHANNEL   equ     SCAN_ALIAS+2            ; long outstanding discovery channel
PROBE_OPEN      equ     PROBE_CHANNEL+4         ; byte channel ownership flag
SORT_COLUMN     equ     PROBE_OPEN+1            ; byte SORT_*
SORT_DESC       equ     SORT_COLUMN+1           ; byte nonzero for descending
ROOT_LENGTH     equ     SORT_DESC+1             ; byte physical prefix length
NEXT_ROOT       equ     ROOT_LENGTH+1           ; byte pending prefix length
PARENT_DEPTH    equ     NEXT_ROOT+1             ; byte number of recorded parents
STATUS_KIND     equ     PARENT_DEPTH+1          ; byte STATUS_*
DELETE_TREE     equ     STATUS_KIND+1          ; byte recursive warning in Delete dialog
STATUS_CODE     equ     DELETE_TREE+1           ; long QDOS status, even aligned
LIST_FIRST      equ     STATUS_CODE+4           ; long first visible row
CLICK_ROW       equ     LIST_FIRST+4            ; long pending row + 1, zero if none
CURRENT_LIST    equ     CLICK_ROW+4             ; LIST_SIZE
NEXT_LIST       equ     CURRENT_LIST+LIST_SIZE  ; LIST_SIZE
SECTORS_FREE    equ     NEXT_LIST+LIST_SIZE     ; long available on displayed medium
SECTORS_TOTAL   equ     SECTORS_FREE+4          ; long zero if information unavailable
CURRENT_PATH    equ     SECTORS_TOTAL+4         ; PATH_SIZE
NEXT_PATH       equ     CURRENT_PATH+PATH_SIZE ; PATH_SIZE
DEVICE_SELECTED equ     NEXT_PATH+PATH_SIZE     ; counted device name or empty for Favorites
PROBE_PATH      equ     DEVICE_SELECTED+8       ; PATH_SIZE
ALIAS_PATHS     equ     PROBE_PATH+PATH_SIZE     ; eight counted real paths
NEXT_ALIAS_PATHS equ    ALIAS_PATHS+DEVICE_UNITS*PATH_SIZE
PARENT_LENGTHS  equ     NEXT_ALIAS_PATHS+DEVICE_UNITS*PATH_SIZE ; PARENT_MAX bytes
DIR_BUFFER      equ     PARENT_LENGTHS+PARENT_MAX
TEXT_BUFFER     equ     DIR_BUFFER+DIR_BUFFER_SIZE
TEXT_CAP        equ     96                      ; status and format scratch bytes
SELECT_COUNT    equ     TEXT_BUFFER+TEXT_CAP    ; long count including offscreen rows
SELECT_ANCHOR   equ     SELECT_COUNT+4          ; long displayed index plus one
POPUP_KIND      equ     SELECT_ANCHOR+4         ; byte POP_* or zero
LIST_STALE      equ     POPUP_KIND+1            ; byte: operation succeeded but scan failed
POPUP_COL       equ     LIST_STALE+1            ; word popup origin in character cells
POPUP_ROW       equ     POPUP_COL+2
EDIT_NAME       equ     POPUP_ROW+2              ; counted editable leaf name
PARAM_MAX       equ     127
EDIT_LIMIT      equ     EDIT_NAME+2+PARAM_MAX+1  ; word maximum bytes for the active field
EDIT_CURSOR     equ     EDIT_LIMIT+2             ; word insertion point, 0 through string length
EDIT_FIRST      equ     EDIT_CURSOR+2           ; word first visible byte of the edit field
ACTION_PATH     equ     EDIT_FIRST+2             ; PATH_SIZE, target of a file action
RENAME_PATH     equ     ACTION_PATH+PATH_SIZE   ; PATH_SIZE
FAIL_LIST       equ     RENAME_PATH+PATH_SIZE   ; LIST_SIZE, old rows owned during report
FAIL_COUNT      equ     FAIL_LIST+LIST_SIZE     ; long count of failed deletes
FAIL_INDEX      equ     FAIL_COUNT+4            ; long current failure's row index
FAIL_NUMBER     equ     FAIL_INDEX+4            ; long 1-based ordinal in report
ACTION_ERROR    equ     FAIL_NUMBER+4           ; long rename / new folder error
; History snapshots a path and its verified ancestor offsets only.
HISTORY_MAX     equ     24
NAV_DEVICE      equ     PATH_SIZE               ; saved DEVICE_SELECTED (8 bytes)
NAV_ROOT        equ     NAV_DEVICE+8
NAV_DEPTH       equ     NAV_ROOT+1
NAV_PARENTS     equ     NAV_DEPTH+1
NAV_SIZE        equ     NAV_PARENTS+PARENT_MAX

HISTORY_COUNT   equ     ACTION_ERROR+4           ; word initialized entries
HISTORY_INDEX   equ     HISTORY_COUNT+2           ; word current history entry
HISTORY         equ     HISTORY_INDEX+2           ; HISTORY_MAX navigation records
SIDEBAR_START   equ     HISTORY+HISTORY_MAX*NAV_SIZE
FAVORITE_MAX    equ     32
FAVORITE_PATH   equ     NAME_MAX+2
FAVORITE_SIZE   equ     FAVORITE_PATH+PATH_SIZE
HIDDEN_MAX      equ     64
HIDDEN_SIZE     equ     8                       ; counted device name

FAVORITE_COUNT  equ     SIDEBAR_START            ; word initialized entries
FAVORITE_FIRST  equ     FAVORITE_COUNT+2         ; word first visible favorite
FAVORITE_ROWS   equ     FAVORITE_FIRST+2         ; word rows in favorite viewport
SIDE_DEV_ROW    equ     FAVORITE_ROWS+2          ; word first device row on screen
SIDE_DEV_COUNT  equ     SIDE_DEV_ROW+2           ; word visible units, including offscreen
SIDEBAR_TARGET  equ     SIDE_DEV_COUNT+2         ; word selected favorite or raw device index
HIDDEN_COUNT    equ     SIDEBAR_TARGET+2         ; word initialized entries
SHOW_HIDDEN     equ     HIDDEN_COUNT+2           ; byte temporary visibility toggle
FAVORITES       equ     SHOW_HIDDEN+2             ; FAVORITE_MAX records
HIDDEN_DEVICES  equ     FAVORITES+FAVORITE_MAX*FAVORITE_SIZE
PREF_RECT       equ     HIDDEN_DEVICES+HIDDEN_MAX*HIDDEN_SIZE ; requested dimensions / origin
PREF_SIDE       equ     PREF_RECT+RECT_SIZE      ; word requested sidebar width
PREF_ORIGIN     equ     PREF_SIDE+2              ; byte mask: bit 0 X, bit 1 Y
SPACE_UNIT      equ     PREF_ORIGIN+1            ; byte SPACE_* display preference
CONFIG_DIRECTORY equ    SPACE_UNIT+1            ; PATH_SIZE, shared directory
CONFIG_PATH     equ     CONFIG_DIRECTORY+PATH_SIZE ; PATH_SIZE, file being opened
CONFIG_RENAME   equ     CONFIG_PATH+PATH_SIZE     ; PATH_SIZE, rename destination
CONFIG_TARGET   equ     CONFIG_RENAME+PATH_SIZE   ; PATH_SIZE, preference edit key
CONFIG_EXPECT_NAME equ  CONFIG_TARGET+PATH_SIZE   ; counted label at the start of an edit
CONFIG_LOCK     equ     CONFIG_EXPECT_NAME+NAME_MAX+2   ; long owned exclusive lock channel
CONFIG_UPDATE   equ     CONFIG_LOCK+4             ; byte transaction operation
SCAN_ANCESTORS  equ     1
SCAN_CFG_PREFIX equ     2
SCAN_TRANSFER   equ     3
DIRECTORY_MODE  equ     CONFIG_UPDATE+1          ; byte zero for listing or SCAN_*
ANCESTOR_MATCH  equ     DIRECTORY_MODE+1          ; word best immediate-child path length
CLIP_ITEMS      equ     ANCESTOR_MATCH+2        ; LIST_SIZE, two vectors of path records
CLIP_MODE       equ     CLIP_ITEMS+LIST_SIZE    ; byte CLIP_COPY or CLIP_CUT
CLIP_PASTE_ROW  equ     CLIP_MODE+1            ; byte Paste row plus one, or zero
CLIP_TOTAL      equ     CLIP_PASTE_ROW+1        ; long number of staged references
TRANSFER_TARGET equ     CLIP_TOTAL+4            ; PATH_SIZE, destination directory
TRANSFER_REMOVE equ     TRANSFER_TARGET+PATH_SIZE ; LIST_SIZE, fallback move paths
TRANSFER_INDEX  equ     TRANSFER_REMOVE+LIST_SIZE ; long current top-level item
TRANSFER_DONE   equ     TRANSFER_INDEX+4       ; long completed items
TRANSFER_FAILED equ     TRANSFER_DONE+4        ; long failed items
TRANSFER_OMIT   equ     TRANSFER_FAILED+4      ; long skipped items
TRANSFER_ERROR  equ     TRANSFER_OMIT+4        ; long batch-level error
TRANSFER_PAGE   equ     TRANSFER_ERROR+4       ; long report row index
TRANSFER_POLICY equ     TRANSFER_PAGE+4        ; byte collision choice for remaining files
TRANSFER_CHOICE equ     TRANSFER_POLICY+1      ; byte modal result, zero while open
TRANSFER_FRAME  equ     TRANSFER_CHOICE+1      ; borrowed transfer frame during a collision
TRANSFER_BYTES  equ     TRANSFER_FRAME+4        ; long remaining bytes of current file
TRANSFER_TICK   equ     TRANSFER_BYTES+4       ; long bytes until next progress repaint
TRANSFER_NEXT   equ     TRANSFER_TICK          ; after copy, next report index or -1
TRANSFER_WORK   equ     TRANSFER_TICK+4        ; long owned file-copy workspace
TRANSFER_STOP   equ     TRANSFER_WORK+4        ; byte user canceled batch
TRANSFER_TYPE_TOP equ   TRANSFER_STOP+1        ; byte current top-level source type
FILE_SIZE_CHARS equ     TRANSFER_TYPE_TOP+1        ; word formatted maximum for current listing
SELECT_NAME     equ     FILE_SIZE_CHARS+2      ; counted display name when one row is selected
TRANSFER_LIMIT_PATH equ SELECT_NAME+2+NAME_MAX ; PATH_SIZE, first blocked child per item
TRANSFER_LIMIT_REPORTS equ TRANSFER_LIMIT_PATH+PATH_SIZE ; LIST_SIZE, owned report details
FILE_MENU_COUNT equ     TRANSFER_LIMIT_REPORTS+LIST_SIZE
MENU_MAX        equ     10                      ; largest menu includes both file roles
FILE_MENU_ITEMS equ     FILE_MENU_COUNT+1
FILE_DEFAULT    equ     FILE_MENU_ITEMS+MENU_MAX ; byte resolved double-click action
FILE_VIEWER     equ     FILE_DEFAULT+1          ; resolved path/template pair or zero
FILE_EDITOR     equ     FILE_VIEWER+4
FILE_MATCH      equ     FILE_EDITOR+4           ; winning name rule or zero

; Association records contain five counted strings and a validated action.
; Match keys are suffixes, =leaf, #type or *. Program and template stay paired.
RULE_MAX        equ     16
MATCH_MAX       equ     NAME_MAX+1
TEMPLATE_MAX    equ     63
APP_TEMPLATE    equ     PATH_SIZE
PROGRAM_SIZE    equ     APP_TEMPLATE+TEMPLATE_MAX+3
RULE_VIEWER     equ     MATCH_MAX+3
RULE_EDITOR     equ     RULE_VIEWER+PROGRAM_SIZE
RULE_ACTION     equ     RULE_EDITOR+PROGRAM_SIZE
RULE_TYPE       equ     RULE_ACTION+2           ; parsed #type, -1 for other keys
RULE_SIZE       equ     RULE_TYPE+2
RULE_COUNT      equ     FILE_MATCH+4
RULES           equ     RULE_COUNT+2
RULE_EXPECT     equ     RULES+RULE_MAX*RULE_SIZE ; snapshot for concurrent edits
RULE_DRAFT      equ     RULE_EXPECT+RULE_SIZE
OPEN_PROGRAM    equ     RULE_DRAFT+RULE_SIZE    ; temporary Open With choice
APPS_INDEX      equ     OPEN_PROGRAM+PROGRAM_SIZE
APPS_FIELD      equ     APPS_INDEX+2            ; word active form row
APPS_MESSAGE    equ     APPS_FIELD+2            ; pointer to counted help or error
APPS_DIRTY      equ     APPS_MESSAGE+4
APPS_REMOVING   equ     APPS_DIRTY+1
MENU_GROUPS     equ     APPS_REMOVING+1         ; word, set bit before each new group
MENU_TOPS       equ     MENU_GROUPS+2           ; byte pixel offsets within menu
MENU_COUNT      equ     MENU_TOPS+MENU_MAX     ; byte number of commands
MENU_HEIGHT     equ     MENU_COUNT+1           ; byte height in pixels
MENU_STEP       equ     MENU_HEIGHT+1          ; byte height of one hit area
MENU_DISABLED   equ     MENU_STEP+1            ; byte mask for unavailable Favorite moves
MENU_HOT        equ     MENU_DISABLED+1        ; byte pointer row, -1 for none
MENU_PAINTED    equ     MENU_HOT+1             ; byte last successfully painted highlight
POPUP_SAVE      equ     MENU_PAINTED+1          ; long owned PE save area, zero if unavailable
POPUP_RECT      equ     POPUP_SAVE+4            ; saved size and origin in window pixels
MENU_PIXELS     equ     POPUP_RECT+RECT_SIZE    ; word current menu width

; Each saved command belongs to one full executable path. The dialog draft
; stays outside the table so a locked configuration reload cannot erase it.
PARAM_SLOTS     equ     16
PARAM_ARGS      equ     PATH_SIZE
PARAM_AUTO      equ     PARAM_ARGS+2+PARAM_MAX+1
PARAM_SIZE      equ     PARAM_AUTO+2
PARAM_REMEMBER  equ     MENU_PIXELS+2           ; byte checkbox, zero or one
PARAM_DOUBLE    equ     PARAM_REMEMBER+1        ; byte checkbox, zero or one
PARAM_SELECTED  equ     PARAM_DOUBLE+1          ; byte whole field selected
PARAM_EXISTED   equ     PARAM_SELECTED+1        ; byte entry present on opening
PARAM_COUNT     equ     PARAM_EXISTED+1         ; word populated entries
PARAM_TABLE     equ     PARAM_COUNT+2
QDOS_HOST       equ     PARAM_TABLE+PARAM_SLOTS*PARAM_SIZE ; byte, nonzero on QDOS
HOME_OVERRIDE   equ     QDOS_HOST+1             ; byte: -h length, 0 absent, $ff invalid
JOYSTICK        equ     HOME_OVERRIDE+1         ; byte: PTR_GEN owns plain Up/Down
APP_STATE       equ     JOYSTICK+2               ; keep EXEC stack word aligned
JOB_STACK       equ     4096                    ; bounded 36-byte directory recursion
JOB_DATA        equ     APP_STATE+JOB_STACK
