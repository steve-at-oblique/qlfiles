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
SAVED_MENU_COLS equ     BUTTON_LEFT+25+1       ; Run with saved parameters
REMEMBER_ROW    equ     6
DOUBLE_ROW      equ     REMEMBER_ROW+1
EDIT_ROW        equ     2
FORM_COLS       equ     MIN_COLS
COMPACT_ROWS    equ     8
CONTEXT_ROW     equ     EDIT_ROW+2              ; context path precedes the field
CONTEXT_ROWS    equ     COMPACT_ROWS+2
DETAIL_ROWS     equ     CONTEXT_ROWS+2          ; parameters and file conflicts
SINGLE_INSET    equ     FORM_COLS-4-(PATH_MAX+1)
APPS_INSET      equ     8                       ; field starts after label
APPS_EDIT_COLS  equ     FORM_COLS-APPS_INSET-4
FORM_ROWS       equ     MIN_ROWS
WITH_FIELD_STEP equ     2
WITH_PROGRAM_ROW equ    4
WITH_ARGS_ROW   equ     WITH_PROGRAM_ROW+WITH_FIELD_STEP
WITH_EDIT_COLS  equ     APPS_EDIT_COLS-10       ; right controls and two-column gap
BUTTON_LEFT     equ     2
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
        bsr     menu_select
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
; coordinates, initial highlight and a pending opening paint.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
popup_position_menu:
        move.b  d2,POPUP_KIND(a6)
        bsr     transfer_menu_prepare
        moveq   #0,d0
        move.w  POINTER+PP_X(a6),d0
        divu    #CHAR_W,d0
        move.w  WIN_COLS(a6),d1
        moveq   #MENU_COLS,d2
        cmpi.b  #POP_MENU_ONE,POPUP_KIND(a6)
        bne.s   .width
        cmpi.b  #FILE_SAVED,FILE_DEFAULT(a6)
        bne.s   .width
        moveq   #SAVED_MENU_COLS,d2
.width:
        sub.w   d2,d1
        mulu    #CHAR_W,d2
        move.w  d2,MENU_PIXELS(a6)
        cmp.w   d1,d0
        bls.s   .column
        move.w  d1,d0
.column:
        move.w  d0,POPUP_COL(a6)
        bset    #DRAW_OPEN_BIT,DRAW_PENDING(a6) ; preserve any pending browser paint
        bra     menu_layout

;------------------------------------------------------------------------------
; popup_menu_rows
; Input: A6 state with a menu open. Output: D0.W command count.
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
        dc.b    MENU_MANY_COUNT,4,MENU_FOLDER_COUNT,4,1,1,1
        even

;------------------------------------------------------------------------------
; popup_dialog
; Input: D0.B dialog kind, A6 state. Output: centered dialog and an opening
; paint request. Keep any pending full redraw. Modifies D0 and CCR.
;------------------------------------------------------------------------------
popup_dialog:
        move.b  d0,POPUP_KIND(a6)
        clr.w   EDIT_FIRST(a6)
        move.w  WIN_COLS(a6),d0
        subi.w  #FORM_COLS,d0
        lsr.w   #1,d0
        move.w  d0,POPUP_COL(a6)
        bsr.s   popup_dialog_rows
        neg.w   d0
        add.w   WIN_ROWS(a6),d0
        lsr.w   #1,d0
        move.w  d0,POPUP_ROW(a6)
        bset    #DRAW_OPEN_BIT,DRAW_PENDING(a6)
        rts

;------------------------------------------------------------------------------
; popup_dialog_rows / popup_edit_width
; Input: A6 state. Output: dialog height or field width in D0.W.
; Modifies D0 and CCR. All dialogs have the same width.
;------------------------------------------------------------------------------
popup_dialog_rows:
        moveq   #FORM_ROWS,d0
        cmpi.b  #POP_APPS,POPUP_KIND(a6)
        bhs.s   .done
        cmpi.b  #POP_PROPERTIES,POPUP_KIND(a6)
        beq.s   .done
        moveq   #DETAIL_ROWS,d0
        cmpi.b  #POP_TRANSFER_COLLISION,POPUP_KIND(a6)
        beq.s   .done
        cmpi.b  #POP_RUN_PARAMS,POPUP_KIND(a6)
        beq.s   .done
        moveq   #COMPACT_ROWS,d0
        cmpi.b  #POP_RUN_ERROR,POPUP_KIND(a6)
        bhs.s   .done
        cmpi.b  #POP_LOCATION,POPUP_KIND(a6)
        beq.s   .done
        cmpi.b  #POP_RENAME_ERROR,POPUP_KIND(a6)
        beq.s   .done
        cmpi.b  #POP_FOLDER_ERROR,POPUP_KIND(a6)
        beq.s   .done
        moveq   #CONTEXT_ROWS,d0
.done:
        rts

popup_edit_width:
        moveq   #WITH_EDIT_COLS,d0
        cmpi.b  #POP_OPEN_WITH,POPUP_KIND(a6)
        beq.s   .done
        moveq   #APPS_EDIT_COLS,d0
        cmpi.b  #POP_APPS,POPUP_KIND(a6)
        bhs.s   .done
        moveq   #PATH_MAX+1,d0                ; spare cell for the end caret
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
; consumes the event. D0.L zero to continue browsing.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
popup_event:
        movem.l d4-d7/a2,-(sp)
        moveq   #0,d7
        move.b  POPUP_KIND(a6),d7
        cmpi.w  #POP_APPS,d7
        bhs     .apps
        cmpi.w  #POP_TRANSFER_COLLISION,d7
        beq     .transfer_dialog
        cmpi.w  #POP_TRANSFER_REPORT,d7
        beq     .transfer_dialog
        cmpi.w  #POP_MENU_LAST,d7
        bls     .menu
        cmpi.b  #KEY_ESCAPE,d6
        beq     .dismiss
        cmpi.w  #POP_DELETE,d7
        beq.s   .dialog_click                 ; Return never confirms deletion
        cmpi.w  #POP_FAVORITE_ADD,d7
        bls     .name_key
        cmpi.w  #POP_RUN_PARAMS,d7
        beq     .name_key
        cmpi.w  #POP_DELETE_ERRORS,d7
        beq.s   .dialog_click
        ; Properties and operation errors have a single Done button.
        cmpi.b  #KEY_ENTER,d6
        beq     .dismiss
        cmpi.b  #KEY_DO,d6
        beq     .name_enter
.dialog_click:
        cmpi.b  #KEY_HIT,d6
        bne     .done
        bsr     popup_cell
        bsr     dialog_button
        bmi     .dismiss
        bne     .primary
        bra     .done
.menu:
        moveq   #-2,d5                        ; dismiss without a command
        cmpi.b  #KEY_ESCAPE,d6
        beq.s   .release
        cmpi.b  #KEY_DO,d6
        beq.s   .release
        bsr     menu_pointer
        cmpi.b  #KEY_HIT,d6
        bne     .done
        cmpi.w  #-1,d5
        beq     .done                         ; border, divider or unavailable
.release:
        ; Restore the menu rectangle before a command can open a dialog.
        bsr     popup_close
        tst.w   d5
        bmi     .done                         ; outside click, Escape or Do
        moveq   #0,d1
        move.b  CLIP_PASTE_ROW(a6),d1
        subq.w  #1,d1
        cmp.w   d1,d5
        beq     .paste
        cmpi.w  #POP_MENU_EMPTY,d7
        beq     .empty_action
        cmpi.w  #POP_MENU_DIRECTORY,d7
        bhi     .sidebar_action
        move.w  d7,d0
        move.w  d5,d1
        bsr     menu_item_command
        cmpi.b  #FOLDER_OPEN,d0
        beq.s   .open_directory
        cmpi.b  #FOLDER_FAVORITE,d0
        beq     .add_directory
        cmpi.b  #FILE_RENAME,d0
        beq.s   .rename
        cmpi.b  #FILE_DELETE,d0
        beq.s   .confirm
        cmpi.b  #FILE_CUT,d0
        beq     .cut_selection
        cmpi.b  #FILE_COPY,d0
        beq     .copy_selection
        bsr     file_menu_action
        bra     .done
.open_directory:
        bsr     selection_selected_row
        bsr     app_enter
        bra     .done
.confirm:
        bsr     action_prepare_delete
        cmpi.l  #1,SELECT_COUNT(a6)
        bne.s   .confirm_ready
        bsr     selection_selected_row
        bsr     action_row_path
.confirm_ready:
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
.option:
        subi.w  #BUTTON_LEFT,d4
        cmpi.w  #REMEMBER_ROW,d5
        bne.s   .double
        cmpi.w  #REMEMBER_COLS,d4
        bhs     .done
        eori.b  #1,PARAM_REMEMBER(a6)
        clr.b   PARAM_DOUBLE(a6)
        bra.s   .options_changed
.double:
        cmpi.w  #DOUBLE_COLS,d4
        bhs     .done
        tst.b   PARAM_REMEMBER(a6)
        beq     .done
        eori.b  #1,PARAM_DOUBLE(a6)
.options_changed:
        bset    #DRAW_DIALOG_BIT,DRAW_PENDING(a6)
        bra     .done
.name_key:
        cmpi.b  #KEY_HIT,d6
        bne     .name_enter
        moveq   #1,d1
        bsr     window_keyrow
        btst    #6,d1                         ; PE maps Space to Hit
        beq.s   .name_click
        moveq   #' ',d6
        bra     .edit_key
.name_click:
        bsr     popup_cell
        bsr     dialog_button
        bmi     .dismiss
        bne     .primary
        cmpi.w  #POP_RUN_PARAMS,d7
        bne.s   .field_click
        cmpi.w  #REMEMBER_ROW,d5
        beq     .option
        cmpi.w  #DOUBLE_ROW,d5
        beq     .option
.field_click:
        bsr     dialog_edit_row
        cmp.w   d0,d5
        bne     .done
        subi.w  #SINGLE_INSET+BUTTON_LEFT,d4
        bsr     popup_edit_width
        cmp.w   d0,d4
        bhs     .done
        add.w   EDIT_FIRST(a6),d4
        cmp.w   EDIT_NAME(a6),d4
        bls.s   .place_cursor
        move.w  EDIT_NAME(a6),d4
.place_cursor:
        tst.b   PARAM_SELECTED(a6)
        beq.s   .compare
        clr.b   PARAM_SELECTED(a6)
        bra.s   .position
.compare:
        cmp.w   EDIT_CURSOR(a6),d4
        beq     .done
.position:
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
        bset    #DRAW_DIALOG_BIT,DRAW_PENDING(a6)
        bra     .done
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
        bsr     popup_close
        lea     EDIT_NAME(a6),a0
        bsr     navigation_open
        bra.s   .done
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
        bsr     popup_close
.done:
        moveq   #0,d0
        movem.l (sp)+,d4-d7/a2
        rts
.paste:
        bsr     transfer_menu_paste
        bra.s   .done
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
        blo     .done
        cmpi.b  #$bf,d6
        bhi     .done
        ; A selected command always starts at cursor zero. Replace it even
        ; when all 127 bytes were occupied.
        tst.b   PARAM_SELECTED(a6)
        beq.s   .insert
        clr.b   PARAM_SELECTED(a6)
        clr.w   EDIT_NAME(a6)
        moveq   #0,d2
.insert:
        cmp.w   EDIT_LIMIT(a6),d2
        bhs     .done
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
        tst.b   PARAM_SELECTED(a6)
        beq.s   .advance
        move.w  d2,d1
        bra.s   .save_cursor
.advance:
        cmp.w   EDIT_NAME(a6),d1
        bhs.s   .done
        addq.w  #1,d1
        bra.s   .save_cursor
.left:
        tst.b   PARAM_SELECTED(a6)
        bne.s   .save_cursor
        tst.w   d1
        beq.s   .done
        subq.w  #1,d1
        bra.s   .save_cursor
.rub_out:
        tst.b   PARAM_SELECTED(a6)
        bne.s   .erase
        tst.w   d1
        beq.s   .done
        subq.w  #1,d1
.delete:
        tst.b   PARAM_SELECTED(a6)
        beq.s   .character
.erase:
        clr.w   EDIT_NAME(a6)
        bra.s   .save_cursor
.character:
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
        clr.b   PARAM_SELECTED(a6)
        move.w  d1,EDIT_CURSOR(a6)
        bset    #DRAW_FIELD_BIT,DRAW_PENDING(a6)
.done:
        rts

;------------------------------------------------------------------------------
; popup_cell
; Input: A6 state and absolute screen pointer position. Output: D4.W column
; and D5.W row relative to the overlay, or -1 if left/above it.
; Modifies D4-D5 and CCR. Strokes may be outside the dialog.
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
; popup_present
; Input: A6 positioned popup over a clean browser. Output: D0.L draw status.
; Modifies D0-D3, A0-A1, CCR and paint state. Save only the rectangle the
; menu or dialog covers. Hover and edit updates reuse the original image.
;------------------------------------------------------------------------------
popup_present:
        clr.b   DRAW_PENDING(a6)
        clr.l   DRAW_ERROR(a6)
        lea     POPUP_RECT(a6),a1
        cmpi.b  #POP_MENU_LAST,POPUP_KIND(a6)
        bhi.s   .dialog
        move.w  MENU_PIXELS(a6),RECT_W(a1)
        moveq   #0,d0
        move.b  MENU_HEIGHT(a6),d0             ; includes frame and group dividers
        bra.s   .rectangle
.dialog:
        bsr     popup_dialog_rows
        mulu    #CHAR_H,d0
        move.w  #FORM_COLS*CHAR_W,RECT_W(a1)
.rectangle:
        move.w  d0,RECT_H(a1)
        move.w  POPUP_COL(a6),d0
        mulu    #CHAR_W,d0
        move.w  d0,RECT_X(a1)
        move.w  POPUP_ROW(a6),d0
        mulu    #CHAR_H,d0
        move.w  d0,RECT_Y(a1)
        bsr.s   popup_save
        bsr     popup_draw
        move.l  DRAW_ERROR(a6),d0
        cmpi.l  #ERR_NC,d0
        bne.s   .done
        st      DRAW_PENDING(a6)               ; never capture a half-painted overlay
.done:
        rts

;------------------------------------------------------------------------------
; popup_save
; Input: A1 points to POPUP_RECT, A6 state without a saved area. Output:
; POPUP_SAVE owns the common-heap image or remains zero on failure.
; Modifies D0-D3, A0-A1 and CCR. D2 packs width and height for IOP.SVPW.
; The save is optional, so keep errors out of the drawing error latch.
;------------------------------------------------------------------------------
popup_save:
        moveq   #0,d1
        move.l  (a1),d2
        moveq   #0,d3
        movea.l WIN_CHANNEL(a6),a0
        moveq   #IOP_SVPW,d0
        trap    #3
        tst.l   d0
        bne.s   .done
        move.l  d1,POPUP_SAVE(a6)
.done:
        rts

;------------------------------------------------------------------------------
; popup_close
; Input: A6 active popup. Output: dismiss and release its image. A pending
; full paint supersedes stale saved pixels.
; Modifies D0-D3, A0-A1, CCR and paint state.
;------------------------------------------------------------------------------
popup_close:
        clr.b   PARAM_SELECTED(a6)
        clr.b   POPUP_KIND(a6)
        tst.b   DRAW_PENDING(a6)
        bmi.s   popup_discard
        ; A missing image or failed restore needs a fresh browser paint.
        move.l  POPUP_SAVE(a6),d0
        beq.s   .redraw
        move.l  a2,-(sp)
        movea.l d0,a2
        lea     POPUP_RECT(a6),a1
        moveq   #0,d1
        moveq   #1,d2
        moveq   #0,d3
        movea.l WIN_CHANNEL(a6),a0
        moveq   #IOP_RSPW,d0
        trap    #3
        movea.l (sp)+,a2
        tst.l   d0
        bne.s   .redraw
        clr.b   DRAW_PENDING(a6)
        bra.s   popup_discard
.redraw:
        st      DRAW_PENDING(a6)

;------------------------------------------------------------------------------
; popup_discard
; Input: A6 state. Output: release any saved pixels on close, full repaint
; or job exit. Modifies D0-D3, A0-A1 and CCR. Never reuse a stale snapshot.
;------------------------------------------------------------------------------
popup_discard:
        move.l  POPUP_SAVE(a6),d0
        beq.s   .done
        movea.l d0,a0
        clr.l   POPUP_SAVE(a6)
        moveq   #SMS_RCHP,d0
        trap    #1
.done:
        rts

;------------------------------------------------------------------------------
; popup_draw
; Input: A6 state. Output: redraws the open overlay above the file listing.
; Modifies D0-D3, A0-A1 and CCR. Subsequent dialog pages reuse the save area.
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
        bsr     menu_draw
        bra     .done
.dialog:
        bsr     popup_dialog_rows
        move.w  d0,d5
        moveq   #FORM_COLS,d3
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
        cmpi.w  #POP_DELETE,d7
        bne.s   .name
        bsr     dialog_delete
        bra     .done
.name:
        cmpi.w  #POP_FAVORITE_ADD,d7
        bhi.s   .report
        bsr     dialog_name
        bra     .done
.report:
        cmpi.w  #POP_DELETE_ERRORS,d7
        bne.s   .error_text
        bsr     dialog_delete_report
        bra     .done
.error_text:
        bsr     dialog_action_error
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
        bne.s   .error_text
        bsr     dialog_parameters
        bra.s   .done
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
; Input: A6 state with a menu, field or dialog update pending.
; Output: D0.L first paint status. Modifies D0-D3, A0-A1 and CCR.
; Retry the same area if PE locks the console. A full repaint always takes
; precedence if the saved image could not be restored.
;------------------------------------------------------------------------------
popup_redraw_edit:
        movem.l d4-d6,-(sp)
        clr.l   DRAW_ERROR(a6)
        move.b  DRAW_PENDING(a6),d5
        clr.b   DRAW_PENDING(a6)
        btst    #DRAW_MENU_BIT,d5
        beq.s   .dialog_check
        bsr     menu_update
        bra.s   .status
.dialog_check:
        btst    #DRAW_DIALOG_BIT,d5
        beq.s   .field
        cmpi.b  #POP_APPS,POPUP_KIND(a6)
        bhs.s   .editor
        bsr     popup_draw                    ; Next replaces only the report
        bra.s   .status
.editor:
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
        bsr     dialog_edit_row
        add.w   d0,d4
        addq.w  #SINGLE_INSET,d6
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
        bsr     window_stripe
        tst.b   PARAM_SELECTED(a6)
        beq.s   .single
        bsr     dialog_inverse
        bra     popup_edit_line
.single:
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
; popup_edit_line
; Input: A6 state, D4.W screen row, D6.W dialog column.
; Output: field text with control bytes in names made visible.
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
        bne.s   .name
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
.name:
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
rename_error_label:
                dc.w 13
                dc.b 'Rename failed'
                even
folder_error_label:
                dc.w 17
                dc.b 'New Folder failed'
                even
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
