;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_popup.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Context menu, confirmation, name entry and operation error overlays.
;==============================================================================

POP_MENU_ONE    equ     1
POP_MENU_MANY   equ     2
POP_MENU_EMPTY  equ     3
POP_MENU_DIRECTORY equ  4
POP_MENU_FAVORITE equ   5
POP_MENU_FAVORITES equ  6
POP_MENU_DEVICE equ     7
POP_MENU_DEVICES equ    8
POP_MENU_LAST   equ     POP_MENU_DEVICES
POP_DELETE      equ     9
POP_RENAME      equ     10
POP_NEW_FOLDER  equ     11
POP_LOCATION    equ     12
POP_FAVORITE_NAME equ   13
POP_FAVORITE_ADD equ    14
POP_DELETE_ERRORS equ   15
POP_RENAME_ERROR equ    16
POP_FOLDER_ERROR equ    17
POP_TRANSFER_COLLISION equ 18
POP_TRANSFER_REPORT equ 19
POP_RUN_PARAMS  equ     20
POP_PROPERTIES  equ     21
POP_RUN_ERROR   equ     22
POP_PROPERTIES_ERROR equ 23
POP_APPS        equ     24
POP_OPEN_WITH   equ     25

MENU_COLS       equ     25
DIALOG_COLS     equ     44
FILE_ERROR_COLS equ     PATH_MAX+5
DIALOG_ROWS     equ     6
DIALOG_BUTTONS  equ     4
EDIT_ROW        equ     2
EDIT_COLS       equ     NAME_MAX+1               ; one extra cell for the end caret
FORM_COLS       equ     MIN_COLS
PATH_ROWS       equ     8
PARAM_ROW       equ     EDIT_ROW+2              ; program path precedes the field
PARAM_ROWS      equ     PATH_ROWS+2
SINGLE_INSET    equ     FORM_COLS-4-(PATH_MAX+1)
APPS_INSET      equ     8                       ; field starts after label
APPS_EDIT_COLS  equ     FORM_COLS-APPS_INSET-4
FORM_ROWS       equ     MIN_ROWS
WITH_FIELD_STEP equ     2
WITH_PROGRAM_ROW equ    4
WITH_ARGS_ROW   equ     WITH_PROGRAM_ROW+WITH_FIELD_STEP
WITH_EDIT_COLS  equ     APPS_EDIT_COLS-10       ; right controls and two-column gap
BUTTON_LEFT     equ     2
BUTTON_RIGHT    equ     24
BUTTON_WIDTH    equ     10

;------------------------------------------------------------------------------
; popup_menu
; Input: A2 clicked row or zero for the directory menu. D4.L is the row
; index plus one when A2 is nonzero. D5.W clicked screen row, A6 state.
; Output: menu state and updated selection if needed.
; Modifies D0-D3, A0-A1 and CCR. Menu fits in the visible application window.
;------------------------------------------------------------------------------
popup_menu:
        moveq   #POP_MENU_EMPTY,d2
        move.l  a2,d0
        beq.s   popup_position_menu
        tst.b   LIST_STALE(a6)
        bne.s   .done
        tst.l   ROW_PICK(a2)
        bgt.s   .selected
        moveq   #0,d3
        bsr     selection_click
.selected:
        cmpi.l  #1,SELECT_COUNT(a6)
        bne.s   .many
        moveq   #POP_MENU_DIRECTORY,d2
        cmpi.b  #TYPE_DIR,ROW_TYPE(a2)
        beq.s   popup_position_menu
        bsr     file_menu_prepare
        moveq   #POP_MENU_ONE,d2
        bra.s   popup_position_menu
.many:
        moveq   #POP_MENU_MANY,d2
        bra.s   popup_position_menu
.done:
        rts

;------------------------------------------------------------------------------
; popup_position_menu
; Input: D2.B menu kind, D5.W clicked screen row, A6 state. Output: popup
; coordinates and a repaint request. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
popup_position_menu:
        move.b  d2,POPUP_KIND(a6)
        bsr     transfer_menu_prepare
        moveq   #0,d0
        move.w  POINTER+PP_X(a6),d0
        divu    #CHAR_W,d0
        move.w  WIN_COLS(a6),d1
        subi.w  #MENU_COLS,d1
        cmp.w   d1,d0
        bls.s   .column
        move.w  d1,d0
.column:
        move.w  d0,POPUP_COL(a6)
        bsr.s   popup_menu_rows
        move.w  WIN_ROWS(a6),d1
        sub.w   d0,d1
        cmp.w   d5,d1
        bls.s   .row
        move.w  d5,d1
.row:
        move.w  d1,POPUP_ROW(a6)
        st      DRAW_PENDING(a6)
.done:
        rts

;------------------------------------------------------------------------------
; popup_menu_rows
; Input: A6 state with a menu open. Output: D0.W menu height in text rows.
; Modifies D0, A0 and CCR.
;------------------------------------------------------------------------------
popup_menu_rows:
        moveq   #0,d0
        move.b  POPUP_KIND(a6),d0
        cmpi.b  #POP_MENU_ONE,d0
        bne.s   .fixed
        move.b  FILE_MENU_COUNT(a6),d0
        rts
.fixed:
        lea     menu_heights-POP_MENU_MANY(pc),a0
        move.b  (a0,d0.w),d0
        tst.b   CLIP_PASTE_ROW(a6)
        beq.s   .check_empty
        addq.w  #1,d0
.check_empty:
        cmpi.b  #POP_MENU_EMPTY,POPUP_KIND(a6)
        bne.s   .done
        tst.w   CURRENT_PATH(a6)
        bne.s   .done
        subq.w  #1,d0
.done:
        rts

menu_heights:
        dc.b    3,4,5,4,1,1,1
        even

;------------------------------------------------------------------------------
; popup_dialog
; Input: D0.B dialog kind, A6 state. Output: centered dialog state and a
; scheduled redraw. Modifies D0, D3 and CCR.
;------------------------------------------------------------------------------
popup_dialog:
        move.b  d0,POPUP_KIND(a6)
        clr.w   EDIT_FIRST(a6)
        bsr.s   popup_dialog_width
        move.w  WIN_COLS(a6),d0
        sub.w   d3,d0
        lsr.w   #1,d0
        move.w  d0,POPUP_COL(a6)
        bsr.s   popup_dialog_rows
        neg.w   d0
        add.w   WIN_ROWS(a6),d0
        lsr.w   #1,d0
        move.w  d0,POPUP_ROW(a6)
        st      DRAW_PENDING(a6)
        rts

;------------------------------------------------------------------------------
; popup_dialog_rows / popup_dialog_width / popup_edit_width
; Input: A6 state. Output: dialog height in D0.W, dialog width in D3.W, or
; field width in D0.W, respectively.
; Modifies the output register and CCR. The location holds a full QL path.
;------------------------------------------------------------------------------
popup_dialog_rows:
        moveq   #FORM_ROWS,d0
        cmpi.b  #POP_APPS,POPUP_KIND(a6)
        bhs.s   .done
        cmpi.b  #POP_PROPERTIES,POPUP_KIND(a6)
        beq.s   .done
        moveq   #PARAM_ROWS,d0
        cmpi.b  #POP_RUN_PARAMS,POPUP_KIND(a6)
        beq.s   .done
        moveq   #PATH_ROWS,d0
        cmpi.b  #POP_LOCATION,POPUP_KIND(a6)
        beq.s   .done
        moveq   #DIALOG_ROWS,d0
.done:
        rts

popup_dialog_width:
        moveq   #FORM_COLS,d3
        cmpi.b  #POP_LOCATION,POPUP_KIND(a6)
        beq.s   .done
        cmpi.b  #POP_PROPERTIES,POPUP_KIND(a6)
        beq.s   .done
        cmpi.b  #POP_APPS,POPUP_KIND(a6)
        bhs.s   .done
        cmpi.b  #POP_RUN_PARAMS,POPUP_KIND(a6)
        beq.s   .done
        moveq   #FILE_ERROR_COLS,d3
        cmpi.b  #POP_RUN_ERROR,POPUP_KIND(a6)
        bhs.s   .done
        cmpi.b  #POP_TRANSFER_COLLISION,POPUP_KIND(a6)
        blo.s   .standard
        moveq   #TRANSFER_DIALOG_COLS,d3
        rts
.standard:
        moveq   #DIALOG_COLS,d3
.done:
        rts
popup_edit_width:
        moveq   #WITH_EDIT_COLS,d0
        cmpi.b  #POP_OPEN_WITH,POPUP_KIND(a6)
        beq.s   .done
        moveq   #APPS_EDIT_COLS,d0
        cmpi.b  #POP_APPS,POPUP_KIND(a6)
        bhs.s   .done
        moveq   #PATH_MAX+1,d0
        cmpi.b  #POP_RUN_PARAMS,POPUP_KIND(a6)
        beq.s   .done
        cmpi.b  #POP_LOCATION,POPUP_KIND(a6)
        beq.s   .done
        moveq   #EDIT_COLS,d0
.done:
        rts

;------------------------------------------------------------------------------
; popup_location
; Input: A6 state. Output: location dialog seeded with the real path. Modifies
; D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
popup_location:
        lea     CURRENT_PATH(a6),a0
        lea     EDIT_NAME(a6),a1
        move.w  (a0),d0
        move.w  d0,EDIT_CURSOR(a6)
        addq.w  #2,d0
        bsr     bytes_copy
        move.w  #PATH_MAX,EDIT_LIMIT(a6)
        moveq   #POP_LOCATION,d0
        bra     popup_dialog

;------------------------------------------------------------------------------
; popup_event
; Input: D6.B PE stroke, A6 state. Output: handles the open overlay and
; consumes the event. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
popup_event:
        movem.l d4-d7/a2,-(sp)
        moveq   #0,d7
        move.b  POPUP_KIND(a6),d7
        cmpi.w  #POP_APPS,d7
        bhs     .apps
        cmpi.w  #POP_RUN_PARAMS,d7
        bhs.s   .file_dialog
        cmpi.w  #POP_TRANSFER_COLLISION,d7
        bhs     .transfer_dialog
        cmpi.b  #KEY_ESCAPE,d6
        beq     .dismiss
        cmpi.w  #POP_MENU_LAST,d7
        bls     .menu
        cmpi.w  #POP_RENAME,d7
        blo.s   .dialog_click
        cmpi.w  #POP_FAVORITE_ADD,d7
        bls     .name_key
.dialog_click:
        cmpi.b  #KEY_HIT,d6
        bne     .done
        bsr     popup_cell
.dialog_cell:
        cmpi.w  #DIALOG_BUTTONS,d5
        bne     .done
        subi.w  #BUTTON_LEFT,d4
        cmpi.w  #BUTTON_WIDTH,d4
        blo     .primary
        subi.w  #BUTTON_RIGHT-BUTTON_LEFT,d4
        cmpi.w  #BUTTON_WIDTH,d4
        bhs     .done
        cmpi.w  #POP_RENAME_ERROR,d7
        blo     .dismiss
        bra     .done
.file_dialog:
        cmpi.b  #KEY_ESCAPE,d6
        beq     .dismiss
        cmpi.w  #POP_RUN_PARAMS,d7
        beq     .name_key
        cmpi.w  #POP_PROPERTIES,d7
        bne.s   .dialog_click
        cmpi.b  #KEY_ENTER,d6
        beq     .dismiss
        cmpi.b  #KEY_DO,d6
        beq     .name_enter
        cmpi.b  #KEY_HIT,d6
        bne     .done
        bsr     popup_cell
        bsr     dialog_button
        bne     .dismiss
        bra     .done
.menu:
        cmpi.b  #KEY_HIT,d6
        beq.s   .menu_click
        cmpi.b  #KEY_DO,d6
        beq     .dismiss
        bra     .done
.menu_click:
        bsr     popup_cell
        cmpi.w  #MENU_COLS,d4
        bhs     .dismiss
        bsr     popup_menu_rows
        cmp.w   d0,d5
        bhs     .dismiss
        clr.b   POPUP_KIND(a6)
        st      DRAW_PENDING(a6)
        moveq   #0,d1
        move.b  CLIP_PASTE_ROW(a6),d1
        subq.w  #1,d1
        cmp.w   d1,d5
        beq     .paste
        cmpi.w  #POP_MENU_EMPTY,d7
        beq     .empty_action
        cmpi.w  #POP_MENU_DIRECTORY,d7
        bhi     .sidebar_action
        cmpi.w  #POP_MENU_ONE,d7
        bne.s   .item_actions
        lea     FILE_MENU_ITEMS(a6),a0
        move.b  (a0,d5.w),d0
        cmpi.b  #FILE_RENAME,d0
        beq.s   .rename
        cmpi.b  #FILE_DELETE,d0
        beq.s   .confirm
        cmpi.b  #FILE_CUT,d0
        beq     .cut_selection
        cmpi.b  #FILE_COPY,d0
        beq     .copy_selection
        bra     .file_action
.item_actions:
        subq.w  #2,d0
        cmp.w   d0,d5
        bhs     .capture
        cmpi.w  #POP_MENU_MANY,d7
        beq.s   .confirm
        cmpi.w  #2,d5
        beq.s   .add_directory
        tst.w   d5
        beq.s   .rename
.confirm:
        bsr     action_prepare_delete
        moveq   #POP_DELETE,d0
        bsr     popup_dialog
        bra     .done
.rename:
        bsr     selection_selected_row
        bsr     action_row_path
        lea     EDIT_NAME(a6),a1
        moveq   #0,d0
        move.b  ROW_NAME_LEN(a2),d0
        move.w  d0,(a1)+
        lea     ROW_NAME(a2),a0
        bsr     bytes_copy
        moveq   #POP_RENAME,d0
        bra.s   .name_dialog
.add_directory:
        bsr     selection_selected_row
        bsr     favorite_prompt_directory
        bra     .done
.file_action:
        bsr     file_menu_action
        bra     .done
.empty_action:
        cmpi.w  #3,d5
        beq     .add_current
        subq.w  #1,d5
        beq     .select_all
        bpl     .refresh
        tst.w   CURRENT_PATH(a6)
        beq     .done
        tst.b   LIST_STALE(a6)
        bne     .done
        clr.w   EDIT_NAME(a6)
        moveq   #POP_NEW_FOLDER,d0
.name_dialog:
        moveq   #NAME_MAX,d1
        sub.w   CURRENT_PATH(a6),d1
        moveq   #0,d2
        move.b  ROOT_LENGTH(a6),d2
        add.w   d2,d1
        move.w  d1,EDIT_LIMIT(a6)
        move.w  EDIT_NAME(a6),EDIT_CURSOR(a6)
        bsr     popup_dialog
        bra     .done
.sidebar_action:
        cmpi.w  #POP_MENU_FAVORITES,d7
        beq     .add_current
        cmpi.w  #POP_MENU_DEVICE,d7
        beq.s   .toggle_device
        cmpi.w  #POP_MENU_DEVICES,d7
        beq.s   .toggle_visibility
        subq.w  #1,d5
        bcs.s   .favorite_name
        beq.s   .remove_favorite
        moveq   #CONFIG_FAVORITE_UP,d4
        subq.w  #1,d5
        beq.s   .move_favorite
        moveq   #CONFIG_FAVORITE_DOWN,d4
.move_favorite:
        bsr     favorite_target
        move.w  d4,d0
        bsr     config_update
        bra     .done
.favorite_name:
        bsr     favorite_target
        move.w  SIDEBAR_TARGET(a6),d0
        bsr     favorite_at
        move.w  (a0),d0
        move.w  d0,EDIT_CURSOR(a6)
        addq.w  #2,d0
        lea     EDIT_NAME(a6),a1
        bsr     bytes_copy
        move.w  #NAME_MAX,EDIT_LIMIT(a6)
        moveq   #POP_FAVORITE_NAME,d0
        bsr     popup_dialog
        bra     .done
.remove_favorite:
        bsr     favorite_target
        moveq   #CONFIG_FAVORITE_REMOVE,d0
        bsr     config_update
        bra     .done
.toggle_device:
        bsr     sidebar_device_target
        bsr     config_update
        bra     .done
.toggle_visibility:
        not.b   SHOW_HIDDEN(a6)
        bsr     sidebar_devices_changed
        bra     .done
.add_current:
        bsr     favorite_prompt_current
        bra     .done
.select_all:
        bsr     selection_all
        bra     .done
.refresh:
        tst.w   CURRENT_PATH(a6)
        beq.s   .devices
        bsr     app_reload
        bra     .done
.devices:
        bsr     devices_refresh
        bra     .done
.name_key:
        cmpi.b  #KEY_HIT,d6
        bne.s   .name_enter
        moveq   #1,d1
        bsr     window_keyrow
        btst    #6,d1                         ; PE maps Space to Hit
        beq.s   .name_click
        moveq   #' ',d6
        bra.s   .edit_key
.name_click:
        bsr     popup_cell
        cmpi.w  #POP_RUN_PARAMS,d7
        beq.s   .single
        cmpi.w  #POP_LOCATION,d7
        bne.s   .name_field
.single:
        bsr     dialog_button
        bmi     .dismiss
        bne     .primary
        bsr     dialog_edit_row
        cmp.w   d0,d5
        bne     .done
        subq.w  #SINGLE_INSET,d4
        bra.s   .caret
.name_field:
        cmpi.w  #EDIT_ROW,d5
        bne     .dialog_cell
.caret:
        subq.w  #BUTTON_LEFT,d4
        bsr     popup_edit_width
        cmp.w   d0,d4
        bhs     .done
        add.w   EDIT_FIRST(a6),d4
        cmp.w   EDIT_NAME(a6),d4
        bls.s   .place_cursor
        move.w  EDIT_NAME(a6),d4
.place_cursor:
        cmp.w   EDIT_CURSOR(a6),d4
        beq     .done
        move.w  d4,EDIT_CURSOR(a6)
        bset    #DRAW_FIELD_BIT,DRAW_PENDING(a6)
        bra     .done
.name_enter:
        cmpi.b  #KEY_ENTER,d6
        beq.s   .primary
        cmpi.b  #KEY_DO,d6
        bne.s   .edit_key
        moveq   #1,d1
        bsr     window_keyrow
        btst    #0,d1                         ; PE maps Return to Do
        bne.s   .primary
        bra     .done
.edit_key:
        bsr     popup_edit_key
        bra     .done
.primary:
        cmpi.w  #POP_RUN_PARAMS,d7
        beq     .run_params
        cmpi.w  #POP_DELETE,d7
        beq.s   .delete
        cmpi.w  #POP_FAVORITE_ADD,d7
        bls.s   .submit_name
        cmpi.w  #POP_DELETE_ERRORS,d7
        bne.s   .dismiss
        move.l  FAIL_NUMBER(a6),d0
        cmp.l   FAIL_COUNT(a6),d0
        beq.s   .dismiss
        bsr     action_next_failure
        bra.s   .redraw
.submit_name:
        tst.w   EDIT_NAME(a6)
        beq.s   .done
        cmpi.w  #POP_LOCATION,d7
        beq.s   .open_location
        cmpi.w  #POP_FAVORITE_NAME,d7
        bhs.s   .save_favorite_name
        bsr     action_named
        bra     .done
.run_params:
        bsr     file_run_params
        bra     .done
.open_location:
        clr.b   POPUP_KIND(a6)
        lea     EDIT_NAME(a6),a0
        bsr     navigation_open
        bra.s   .redraw
.save_favorite_name:
        moveq   #CONFIG_FAVORITE_RENAME,d0
        cmpi.w  #POP_FAVORITE_NAME,d7
        beq.s   .save_favorite
        moveq   #CONFIG_FAVORITE_ADD,d0
.save_favorite:
        bsr     config_update
        bra.s   .close
.delete:
        bsr     action_delete
        bra     .done
.dismiss:
        cmpi.w  #POP_DELETE,d7
        bne.s   .report
        bsr     action_cancel_delete
        bra.s   .close
.report:
        cmpi.w  #POP_DELETE_ERRORS,d7
        bne.s   .close
        bsr     action_report_close
.close:
        clr.b   POPUP_KIND(a6)
.redraw:
        st      DRAW_PENDING(a6)
.done:
        movem.l (sp)+,d4-d7/a2
        rts
.paste:
        bsr     transfer_menu_paste
        bra.s   .done
.capture:
        cmp.w   d0,d5
        bne.s   .copy_selection
.cut_selection:
        moveq   #CLIP_CUT,d0
        bra.s   .capture_selection
.copy_selection:
        moveq   #CLIP_COPY,d0
.capture_selection:
        bsr     clipboard_capture
        bra.s   .done
.transfer_dialog:
        bsr     transfer_dialog_event
        bra.s   .done
.apps:
        bsr     apps_event
        bra.s   .done

;------------------------------------------------------------------------------
; popup_edit_key
; Input: D6.B keyboard stroke, A6 state. Output: edits the counted name or
; moves its insertion point. Modifies D0-D2, A0-A1 and CCR. State changes
; schedule a repaint of the field. Key behavior follows QL Studio.
;------------------------------------------------------------------------------
popup_edit_key:
        move.w  EDIT_CURSOR(a6),d1
        move.w  EDIT_NAME(a6),d2
        cmpi.b  #KEY_LEFT,d6
        beq.s   .left
        cmpi.b  #KEY_RIGHT,d6
        beq.s   .right
        cmpi.b  #KEY_BACKSPACE,d6
        beq.s   .rub_out
        cmpi.b  #KEY_DELETE_LEFT,d6
        beq.s   .rub_out
        cmpi.b  #KEY_DELETE,d6
        beq.s   .delete
        cmpi.b  #KEY_DELETE_RIGHT,d6
        beq.s   .delete
        cmpi.b  #' ',d6
        blo.s   .done
        cmpi.b  #$bf,d6
        bhi.s   .done
        cmp.w   EDIT_LIMIT(a6),d2
        bhs.s   .done
        ; Open one byte at the caret by moving the overlapping suffix backwards.
        lea     EDIT_NAME+2(a6),a0
        lea     (a0,d2.w),a1
        move.w  d2,d0
        sub.w   d1,d0
        bra.s   .insert_count
.shift_right:
        subq.l  #1,a1
        move.b  (a1),1(a1)
.insert_count:
        dbra    d0,.shift_right
        move.b  d6,(a0,d1.w)
        addq.w  #1,EDIT_NAME(a6)
.right:
        cmp.w   EDIT_NAME(a6),d1
        bhs.s   .done
        addq.w  #1,d1
        bra.s   .save_cursor
.left:
        tst.w   d1
        beq.s   .done
        subq.w  #1,d1
        bra.s   .save_cursor
.rub_out:
        tst.w   d1
        beq.s   .done
        subq.w  #1,d1
.delete:
        cmp.w   d2,d1
        bhs.s   .done
        subq.w  #1,d2
        move.w  d2,EDIT_NAME(a6)
        lea     EDIT_NAME+2(a6),a1
        adda.w  d1,a1
        lea     1(a1),a0
        move.w  d2,d0
        sub.w   d1,d0
        bsr     bytes_copy
.save_cursor:
        move.w  d1,EDIT_CURSOR(a6)
        bset    #DRAW_FIELD_BIT,DRAW_PENDING(a6)
.done:
        rts

;------------------------------------------------------------------------------
; popup_cell
; Input: A6 state and absolute screen pointer position. Output: D4.W column
; and D5.W row relative to the overlay, or -1 if left/above it.
; Modifies D4-D5 and CCR. A captured menu stroke may be outside the console.
;------------------------------------------------------------------------------
popup_cell:
        move.l  POINTER_POS(a6),d4
        moveq   #0,d5
        move.w  d4,d5
        swap    d4
        andi.l  #$ffff,d4
        sub.w   WIN_RECT+RECT_X(a6),d4
        sub.w   WIN_RECT+RECT_Y(a6),d5
        bmi.s   .outside
        tst.w   d4
        bmi.s   .outside
        divu    #CHAR_W,d4
        divu    #CHAR_H,d5
        sub.w   POPUP_COL(a6),d4
        sub.w   POPUP_ROW(a6),d5
        rts
.outside:
        moveq   #-1,d4
        moveq   #-1,d5
        rts

;------------------------------------------------------------------------------
; popup_draw
; Input: A6 state. Output: redraws the open overlay above the file listing.
; Modifies D0-D3, A0-A1 and CCR. The main repaint removes closed overlays.
;------------------------------------------------------------------------------
popup_draw:
        movem.l d4-d7/a2,-(sp)
        moveq   #0,d7
        move.b  POPUP_KIND(a6),d7
        beq     .done
        move.w  POPUP_ROW(a6),d4
        move.w  POPUP_COL(a6),d6
        cmpi.w  #POP_MENU_LAST,d7
        bhi     .dialog
        bsr     popup_menu_rows
        move.w  d0,d5
        moveq   #MENU_COLS,d3
        bsr     popup_background
        cmpi.w  #POP_MENU_ONE,d7
        bne.s   .other_menu
        bsr     file_menu_draw
        bra     .done
.other_menu:
        cmpi.w  #POP_MENU_EMPTY,d7
        beq.s   .empty
        cmpi.w  #POP_MENU_MANY,d7
        beq.s   .delete
        cmpi.w  #POP_MENU_DIRECTORY,d7
        bhi.s   .side_menu
        lea     rename_label(pc),a1
        bsr     popup_line
        addq.w  #1,d4
.delete:
        lea     delete_label(pc),a1
        bsr     popup_line
        cmpi.w  #POP_MENU_DIRECTORY,d7
        bne.s   .item_tail
        addq.w  #1,d4
        lea     add_favorite_label(pc),a1
        bsr     popup_line
.item_tail:
        addq.w  #1,d4
        lea     cut_label(pc),a1
        bsr     popup_line
        addq.w  #1,d4
        lea     copy_label(pc),a1
        bsr     popup_line
        bra     .done
.empty:
        lea     folder_label(pc),a1
        bsr     popup_line
        addq.w  #1,d4
        lea     select_label(pc),a1
        bsr     popup_line
        addq.w  #1,d4
        lea     refresh_label(pc),a1
        bsr     popup_line
        tst.w   CURRENT_PATH(a6)
        beq     .done
        addq.w  #1,d4
.add_favorite:
        lea     add_favorite_label(pc),a1
        bra.s   .menu_label
.side_menu:
        cmpi.w  #POP_MENU_FAVORITES,d7
        beq.s   .add_favorite
        cmpi.w  #POP_MENU_DEVICE,d7
        beq.s   .device
        cmpi.w  #POP_MENU_DEVICES,d7
        beq.s   .visibility
        lea     favorite_rename_label(pc),a1
        bsr     popup_line
        addq.w  #1,d4
        lea     favorite_remove_label(pc),a1
        bsr     popup_line
        addq.w  #1,d4
        lea     favorite_up_label(pc),a1
        tst.w   SIDEBAR_TARGET(a6)
        bne.s   .up
        lea     unavailable_label(pc),a1
.up:
        bsr     popup_line
        addq.w  #1,d4
        lea     favorite_down_label(pc),a1
        move.w  SIDEBAR_TARGET(a6),d0
        addq.w  #1,d0
        cmp.w   FAVORITE_COUNT(a6),d0
        blo.s   .menu_label
        lea     unavailable_label(pc),a1
        bra.s   .menu_label
.device:
        move.w  SIDEBAR_TARGET(a6),d0
        bsr     device_at
        bsr     sidebar_hidden
        lea     hide_device_label(pc),a1
        move.l  a0,d0
        beq.s   .menu_label
        lea     show_device_label(pc),a1
        bra.s   .menu_label
.visibility:
        lea     show_hidden_label(pc),a1
        tst.b   SHOW_HIDDEN(a6)
        beq.s   .menu_label
        lea     hide_hidden_label(pc),a1
.menu_label:
        bsr     popup_line
        tst.b   CLIP_PASTE_ROW(a6)
        beq     .done
        addq.w  #1,d4
        lea     paste_label(pc),a1
        bsr     popup_line
        bra     .done
.dialog:
        bsr     popup_dialog_rows
        move.w  d0,d5
        bsr     popup_dialog_width
        bsr     popup_background
        cmpi.w  #POP_LOCATION,d7
        bne.s   .other
        bsr     dialog_path
        bra     .done
.other:
        cmpi.w  #POP_APPS,d7
        bhs     .apps
        cmpi.w  #POP_RUN_PARAMS,d7
        bhs     .draw_file
        cmpi.w  #POP_TRANSFER_COLLISION,d7
        bhs     .draw_transfer
        addq.w  #1,d4
        lea     confirm_label(pc),a0
        cmpi.w  #POP_DELETE,d7
        beq.s   .confirm_text
        cmpi.w  #POP_DELETE_ERRORS,d7
        bhs     .error_text
        lea     rename_label(pc),a1
        cmpi.w  #POP_RENAME,d7
        beq.s   .name
        lea     folder_label(pc),a1
        cmpi.w  #POP_NEW_FOLDER,d7
        beq.s   .name
        lea     favorite_rename_label(pc),a1
        cmpi.w  #POP_FAVORITE_NAME,d7
        beq.s   .name
        lea     add_favorite_label(pc),a1
.name:
        bsr     popup_line
        addq.w  #1,d4
        bsr     popup_draw_edit
        lea     confirm_button(pc),a1
        bra.s   .buttons
.confirm_text:
        lea     TEXT_BUFFER(a6),a1
        move.w  (a0)+,d0
        bsr     bytes_copy
        move.l  SELECT_COUNT(a6),d0
        bsr     format_uint
        lea     items_label(pc),a0
        cmpi.l  #1,SELECT_COUNT(a6)
        bne.s   .items
        lea     item_label(pc),a0
.items:
        move.w  (a0)+,d0
        bsr     bytes_copy
        bsr     popup_buffer
        cmpi.l  #1,SELECT_COUNT(a6)
        bne.s   .warning
        addq.w  #1,d4
        lea     SELECT_NAME(a6),a1
        bsr     popup_line
.warning:
        tst.b   DELETE_TREE(a6)
        beq.s   .delete_button
        addq.w  #1,d4
        lea     tree_warning(pc),a1
        bsr     popup_line
.delete_button:
        lea     delete_button(pc),a1
.buttons:
        move.w  POPUP_ROW(a6),d4
        addq.w  #DIALOG_BUTTONS,d4
        bsr     popup_line
        lea     cancel_button(pc),a1
        bra     .right_button
.error_text:
        lea     rename_error_label(pc),a1
        cmpi.w  #POP_RENAME_ERROR,d7
        beq.s   .named_error
        lea     folder_error_label(pc),a1
        cmpi.w  #POP_FOLDER_ERROR,d7
        beq.s   .named_error
        lea     failed_label(pc),a0
        lea     TEXT_BUFFER(a6),a1
        move.w  (a0)+,d0
        bsr     bytes_copy
        move.l  FAIL_NUMBER(a6),d0
        bsr     format_uint
        move.b  #'/',(a1)+
        move.l  FAIL_COUNT(a6),d0
        bsr     format_uint
        bsr     popup_buffer
        bsr     action_failure_row
        lea     ROW_NAME(a2),a0
        moveq   #0,d0
        move.b  ROW_NAME_LEN(a2),d0
        addq.w  #1,d4
        bsr     popup_safe_name
        move.l  ROW_PICK(a2),d0
        bra.s   .code
.named_error:
        bsr     popup_line
        addq.w  #1,d4
        bsr     popup_edit_line
        move.l  ACTION_ERROR(a6),d0
.code:
        addq.w  #1,d4
        bsr     format_error_reason
        move.l  a0,d1
        beq.s   .code_number
        movea.l a0,a1
        bsr     popup_line
        bra.s   .error_buttons
.code_number:
        lea     TEXT_BUFFER(a6),a1
        lea     error_text(pc),a0
        bsr     format_error_number
        bsr     popup_buffer
.error_buttons:
        addq.w  #1,d4
        lea     done_button(pc),a1
        cmpi.w  #POP_DELETE_ERRORS,d7
        bne.s   .last_button
        move.l  FAIL_NUMBER(a6),d0
        cmp.l   FAIL_COUNT(a6),d0
        beq.s   .last_button
        lea     next_button(pc),a1
        bsr     popup_line
        lea     done_button(pc),a1
.right_button:
        move.w  d6,d1
        addi.w  #BUTTON_RIGHT,d1
        move.w  d4,d2
        bsr     window_text
        bra     .done
.last_button:
        bsr     popup_line
.done:
        movem.l (sp)+,d4-d7/a2
        rts
.draw_transfer:
        bsr     transfer_dialog_draw
        bra.s   .done
.draw_file:
        cmpi.w  #POP_PROPERTIES,d7
        beq.s   .properties
        cmpi.w  #POP_RUN_PARAMS,d7
        bne.s   .file_error
        bsr     dialog_parameters
        bra     .done
.file_error:
        addq.w  #1,d4
        lea     run_error_label(pc),a1
        cmpi.w  #POP_RUN_ERROR,d7
        beq.s   .error_path
        lea     properties_error_label(pc),a1
.error_path:
        bsr     popup_line
        addq.w  #1,d4
        bsr     file_path_line
        move.l  ACTION_ERROR(a6),d0
        bra     .code
.properties:
        bsr     file_properties_draw
        bra     .done
.apps:
        cmpi.w  #POP_OPEN_WITH,d7
        beq.s   .with
        bsr     apps_draw
        bra     .done
.with:
        bsr     with_draw
        bra     .done

;------------------------------------------------------------------------------
; popup_redraw_edit
; Input: A6 state with a field or dialog update pending.
; Output: D0.L first paint status. Modifies D0-D3, A0-A1 and CCR.
; Retry the same area if PE locks the console. A full repaint always takes
; precedence in app_main, including when replacing a menu with a dialog.
;------------------------------------------------------------------------------
popup_redraw_edit:
        movem.l d4-d6,-(sp)
        clr.l   DRAW_ERROR(a6)
        move.b  DRAW_PENDING(a6),d5
        clr.b   DRAW_PENDING(a6)
        btst    #DRAW_DIALOG_BIT,d5
        beq.s   .field
        cmpi.b  #POP_APPS,POPUP_KIND(a6)
        beq.s   .dialog
        bsr     with_update
        bra.s   .status
.dialog:
        bsr     apps_update
        bra.s   .status
.field:
        move.w  POPUP_ROW(a6),d4
        move.w  POPUP_COL(a6),d6
        cmpi.b  #POP_OPEN_WITH,POPUP_KIND(a6)
        bne.s   .apps
        addq.w  #WITH_PROGRAM_ROW,d4
        cmpi.w  #APPS_FIRST_PATH,APPS_FIELD(a6)
        beq.s   .inset
        addq.w  #WITH_FIELD_STEP,d4
        bra.s   .inset
.apps:
        cmpi.b  #POP_APPS,POPUP_KIND(a6)
        blo.s   .standard
        move.w  APPS_FIELD(a6),d0
        bsr     apps_field_row
.inset:
        addq.w  #APPS_INSET,d6
        bra.s   .draw
.standard:
        cmpi.b  #POP_RUN_PARAMS,POPUP_KIND(a6)
        beq.s   .single
        cmpi.b  #POP_LOCATION,POPUP_KIND(a6)
        bne.s   .row
.single:
        bsr     dialog_edit_row
        add.w   d0,d4
        addq.w  #SINGLE_INSET,d6
        bra.s   .draw
.row:
        addq.w  #EDIT_ROW,d4
.draw:
        bsr.s   popup_draw_edit
.status:
        move.l  DRAW_ERROR(a6),d0
        cmpi.l  #ERR_NC,d0
        bne.s   .done
        move.b  d5,DRAW_PENDING(a6)
.done:
        movem.l (sp)+,d4-d6
        rts

;------------------------------------------------------------------------------
; popup_draw_edit
; Input: D4.W field row, D6.W inset origin, A6 state. Output: input field
; with an inverse caret on the character at the insertion point, or a space
; at the end. Restores dialog text colours. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
popup_draw_edit:
        move.l  d5,-(sp)
        moveq   #INK_BLACK,d1
        move.w  d6,d2
        addq.w  #BUTTON_LEFT,d2
        mulu    #CHAR_W,d2
        bsr     popup_edit_width
        subq.w  #1,d0
        move.w  EDIT_CURSOR(a6),d3
        cmp.w   EDIT_FIRST(a6),d3
        blo.s   .field_start
        sub.w   d0,d3
        cmp.w   EDIT_FIRST(a6),d3
        ble.s   .field_width
.field_start:
        move.w  d3,EDIT_FIRST(a6)
.field_width:
        addq.w  #1,d0
        mulu    #CHAR_W,d0
        move.w  d0,d3
        moveq   #1,d5
        cmpi.b  #POP_RUN_PARAMS,POPUP_KIND(a6)
        bhs.s   .stripe
        cmpi.b  #POP_LOCATION,POPUP_KIND(a6)
        bne.s   .plain
.stripe:
        bsr     window_stripe
        bra.s   .ink
.plain:
        bsr     window_fill_region
        moveq   #IOW_SSTR,d0
        moveq   #INK_BLACK,d1
        bsr     window_io
.ink:
        move.l  (sp)+,d5
        moveq   #INK_WHITE,d1
        bsr     window_ink
        bsr     popup_edit_line
        bsr     dialog_inverse
        lea     TEXT_BUFFER(a6),a1
        move.w  EDIT_CURSOR(a6),d0
        sub.w   EDIT_FIRST(a6),d0
        adda.w  d0,a1
        move.w  EDIT_CURSOR(a6),d1
        cmp.w   EDIT_NAME(a6),d1
        bne.s   .caret
        move.b  #' ',(a1)
.caret:
        move.w  d6,d1
        addq.w  #BUTTON_LEFT,d1
        add.w   d0,d1
        move.w  d4,d2
        moveq   #1,d3
        bra     window_write

;------------------------------------------------------------------------------
; popup_edit_line / popup_safe_name
; Input: A6 state, D4.W screen row, D6.W dialog column. For a cached name,
; A0 points to its D0.W bytes. Output: name with control bytes made visible.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
popup_edit_line:
        lea     EDIT_NAME(a6),a0
        move.w  (a0)+,d0
        cmpi.b  #POP_APPS,POPUP_KIND(a6)
        bhs.s   .params
        cmpi.b  #POP_RUN_PARAMS,POPUP_KIND(a6)
        beq.s   .params
        cmpi.b  #POP_LOCATION,POPUP_KIND(a6)
        bne.s   popup_safe_name
        lea     TEXT_BUFFER(a6),a1
        moveq   #PATH_MAX,d1
        bsr     format_name
        bra     popup_buffer
.params:
        move.w  EDIT_FIRST(a6),d1
        adda.w  d1,a0
        sub.w   d1,d0
        move.w  d0,d1
        bsr     popup_edit_width
        cmp.w   d1,d0
        bls.s   .visible
        move.w  d1,d0
.visible:
        lea     TEXT_BUFFER(a6),a1
        bsr     bytes_copy
        bra     popup_buffer
popup_safe_name:
        lea     TEXT_BUFFER(a6),a1
        moveq   #NAME_MAX,d1
        bsr     format_name
        bra     popup_buffer

;------------------------------------------------------------------------------
; popup_background
; Input: D3.W width in columns, D4.W start row, D5.W height, D6.W column,
; A6 state. Output: solid green overlay and black text attributes.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
popup_background:
        mulu    #CHAR_W,d3
        move.w  d6,d2
        mulu    #CHAR_W,d2
        moveq   #INK_GREEN,d1
        bsr     window_fill_region

;------------------------------------------------------------------------------
; dialog_inverse
; Input: A6 console state. Output: black text on a green strip.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
dialog_inverse:
        moveq   #IOW_SSTR,d0
        moveq   #INK_GREEN,d1
        bsr     window_io
        moveq   #INK_BLACK,d1
        bra     window_ink

;------------------------------------------------------------------------------
; popup_line / popup_buffer
; Input: A1 counted string or end of TEXT_BUFFER, D4.W row, D6.W overlay
; column, A6 state. Output: a line inset from the left edge.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
popup_line:
        move.w  (a1)+,d3
        bra.s   popup_write
popup_buffer:
        lea     TEXT_BUFFER(a6),a0
        suba.l  a0,a1
        move.w  a1,d3
        movea.l a0,a1
popup_write:
        move.w  d6,d1
        addq.w  #BUTTON_LEFT,d1
        move.w  d4,d2
        bra     window_write

rename_label:   dc.w 6
                dc.b 'Rename'
delete_label:   dc.w 6
                dc.b 'Delete'
folder_label:   dc.w 10
                dc.b 'New Folder'
select_label:   dc.w 10
                dc.b 'Select All'
refresh_label:  dc.w 7
                dc.b 'Refresh'
                even
confirm_label:  dc.w .end-confirm_label-2
                dc.b 'Permanently delete '
.end:
                even
tree_warning:   dc.w .end-tree_warning-2
                dc.b 'Includes all files and subfolders.'
.end:
                even
item_label:     dc.w 6
                dc.b ' item?'
items_label:    dc.w 7
                dc.b ' items?'
                even
failed_label:   dc.w 15
                dc.b 'Delete failure '
                even
rename_error_label:
                dc.w 13
                dc.b 'Rename failed'
                even
folder_error_label:
                dc.w 17
                dc.b 'New Folder failed'
                even
delete_button:  dc.w 8
                dc.b '[Delete]'
confirm_button: dc.w 4
                dc.b '[OK]'
cancel_button:  dc.w 8
                dc.b '[Cancel]'
next_button:    dc.w 6
                dc.b '[Next]'
done_button:    dc.w 6
                dc.b '[Done]'

add_favorite_label:
        dc.w    16
        dc.b    'Add to Favorites'
favorite_rename_label:
        dc.w    15
        dc.b    'Rename Favorite'
        even
favorite_remove_label:
        dc.w    15
        dc.b    'Remove Favorite'
        even
favorite_up_label:
        dc.w    7
        dc.b    'Move Up'
        even
favorite_down_label:
        dc.w    9
        dc.b    'Move Down'
        even
unavailable_label:
        dc.w    1
        dc.b    '-'
        even
hide_device_label:
        dc.w    11
        dc.b    'Hide Device'
        even
show_device_label:
        dc.w    11
        dc.b    'Show Device'
        even
show_hidden_label:
        dc.w    19
        dc.b    'Show Hidden Devices'
        even
hide_hidden_label:
        dc.w    19
        dc.b    'Hide Hidden Devices'
        even
location_label:
        dc.w    14
        dc.b    'Directory Path'
