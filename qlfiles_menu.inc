;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_menu.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Right-click menus. Each entry has a pixel offset shared by painting, pointer
; feedback and command dispatch. Dividers never consume command numbers.
;==============================================================================

MENU_ROOMY      equ     16
MENU_COMPACT    equ     12
MENU_MARGIN     equ     4                       ; includes the frame
MENU_GAP        equ     4                       ; includes a one-pixel rule
MENU_WIDTH      equ     MENU_COLS*CHAR_W
MENU_INNER      equ     MENU_WIDTH-2*FRAME_WIDTH
MENU_TAIL       equ     5                       ; Cut, Copy, Rename, Delete, Properties

;------------------------------------------------------------------------------
; menu_layout
; Input: D5.W clicked window row, A6 prepared menu and optional Paste action.
; Output: height, row offsets, origin and initial hover. Modifies D0-D3,
; A0-A1 and CCR. Try Roomy first. Even ten Compact commands, three gaps
; and two margins fit the minimum 140-pixel window exactly.
;------------------------------------------------------------------------------
menu_layout:
        move.l  d5,-(sp)
        bsr     popup_menu_rows
        move.b  d0,MENU_COUNT(a6)
        clr.b   MENU_DISABLED(a6)
        moveq   #0,d1
        move.b  POPUP_KIND(a6),d1
        cmpi.b  #POP_MENU_ONE,d1
        bne.s   .fixed
        subq.w  #MENU_TAIL,d0
        moveq   #%10101,d2                    ; before Cut, Rename and Properties
        lsl.w   d0,d2
        bra.s   .measure
.fixed:
        moveq   #0,d2
        lea     .groups-POP_MENU_MANY(pc),a0
        move.b  (a0,d1.w),d2
        cmpi.b  #POP_MENU_FAVORITE,d1
        bne.s   .paste
        move.w  SIDEBAR_TARGET(a6),d0
        bne.s   .down
        bset    #2,MENU_DISABLED(a6)
.down:
        addq.w  #1,d0
        cmp.w   FAVORITE_COUNT(a6),d0
        blo.s   .paste
        bset    #3,MENU_DISABLED(a6)
.paste:
        moveq   #0,d0
        move.b  CLIP_PASTE_ROW(a6),d0
        beq.s   .measure
        subq.w  #1,d0
        bset    d0,d2
.measure:
        move.w  d2,MENU_GROUPS(a6)
        moveq   #MENU_ROOMY,d3
.layout:
        lea     MENU_TOPS(a6),a0
        moveq   #MENU_MARGIN,d0
        moveq   #0,d1
.row:
        btst    d1,d2
        beq.s   .top
        addq.w  #MENU_GAP,d0
.top:
        move.b  d0,(a0)+
        add.w   d3,d0
        addq.w  #1,d1
        cmp.b   MENU_COUNT(a6),d1
        blo.s   .row
        addq.w  #MENU_MARGIN,d0
        moveq   #0,d1
        move.w  WIN_RECT+RECT_H(a6),d1
        sub.w   d0,d1
        bcc.s   .fits
        moveq   #MENU_COMPACT,d3
        bra.s   .layout
.fits:
        move.b  d3,MENU_STEP(a6)
        move.b  d0,MENU_HEIGHT(a6)
        divu    #CHAR_H,d1
        cmp.w   d5,d1
        bls.s   .place
        move.w  d5,d1
.place:
        move.w  d1,POPUP_ROW(a6)
        st      MENU_PAINTED(a6)
        st      MENU_HOT(a6)
        bsr.s   menu_pointer
        move.l  (sp)+,d5
        rts

; Bit n inserts a rule above command n. Only existing rows are measured.
.groups:
        dc.b    %100,%1010,%10100,%100,0,0,0     ; many, empty, folder, sidebar
        even

;------------------------------------------------------------------------------
; menu_pointer
; Input: A6 menu and latest absolute pointer position. Output: D5.W command
; index, -1 for a gap or disabled command, -2 outside. Updates MENU_HOT and
; requests a repaint only on transitions. Modifies D0-D3, D5, A0 and CCR.
;------------------------------------------------------------------------------
menu_pointer:
        moveq   #-2,d5
        move.w  POPUP_COL(a6),d0
        mulu    #CHAR_W,d0
        add.w   WIN_RECT+RECT_X(a6),d0
        move.w  POINTER_POS(a6),d1
        sub.w   d0,d1
        cmpi.w  #MENU_WIDTH,d1
        bhs.s   .clear
        move.w  POPUP_ROW(a6),d0
        mulu    #CHAR_H,d0
        add.w   WIN_RECT+RECT_Y(a6),d0
        move.w  POINTER_POS+2(a6),d2
        sub.w   d0,d2
        moveq   #0,d0
        move.b  MENU_HEIGHT(a6),d0
        cmp.w   d0,d2
        bhs.s   .clear
        subi.w  #FRAME_WIDTH,d1
        cmpi.w  #MENU_INNER,d1
        bhs.s   .gap
        lea     MENU_TOPS(a6),a0
        moveq   #0,d5
.find:
        move.b  d2,d1
        sub.b   (a0)+,d1
        bcs.s   .gap
        cmp.b   MENU_STEP(a6),d1
        blo.s   .found
        addq.w  #1,d5
        cmp.b   MENU_COUNT(a6),d5
        blo.s   .find
.gap:
        moveq   #-1,d5
.clear:
        moveq   #-1,d0
        bra.s   .set
.found:
        btst    d5,MENU_DISABLED(a6)
        bne.s   .gap
        move.w  d5,d0
.set:
        cmp.b   MENU_HOT(a6),d0
        beq.s   .done
        move.b  d0,MENU_HOT(a6)
        bset    #DRAW_MENU_BIT,DRAW_PENDING(a6)
.done:
        rts

;------------------------------------------------------------------------------
; menu_draw
; Input: D4.W top row, D6.W left column, A6 prepared menu. Output: frame,
; rules, labels and current highlight. Modifies D0-D5, D7, A0-A1,
; TEXT_BUFFER, DRAW_ERROR and CCR. Hover updates leave the frame intact.
;------------------------------------------------------------------------------
menu_draw:
        moveq   #0,d5
        moveq   #0,d0
        moveq   #INK_GREEN,d1
        move.w  #MENU_WIDTH,d2
        moveq   #0,d3
        move.b  MENU_HEIGHT(a6),d3
        bsr     dialog_block
        moveq   #FRAME_WIDTH,d5
        moveq   #FRAME_WIDTH,d0
        moveq   #INK_BLACK,d1
        move.w  #MENU_INNER,d2
        moveq   #0,d3
        move.b  MENU_HEIGHT(a6),d3
        subq.w  #2*FRAME_WIDTH,d3
        bsr     dialog_block
        moveq   #0,d7
.next:
        move.w  MENU_GROUPS(a6),d0
        btst    d7,d0
        beq.s   .label
        lea     MENU_TOPS(a6),a0
        moveq   #0,d5
        move.b  (a0,d7.w),d5
        subq.w  #MENU_GAP/2,d5
        moveq   #CHAR_W,d0
        moveq   #INK_GREEN,d1
        move.w  #MENU_WIDTH-2*CHAR_W,d2
        moveq   #1,d3
        bsr     dialog_block
.label:
        bsr     menu_draw_row
        addq.w  #1,d7
        cmp.b   MENU_COUNT(a6),d7
        blo.s   .next
        move.b  MENU_HOT(a6),MENU_PAINTED(a6)
        rts

;------------------------------------------------------------------------------
; menu_update
; Input: A6 menu with pending hover change. Output: restore the previous
; row and highlight the new row, leaving the browser and dividers intact.
; Modifies D0-D3, A0-A1, TEXT_BUFFER, DRAW_ERROR and CCR. A locked console
; retries the same pair using the last successful highlight.
;------------------------------------------------------------------------------
menu_update:
        movem.l d4-d7,-(sp)
        move.w  POPUP_ROW(a6),d4
        move.w  POPUP_COL(a6),d6
        moveq   #0,d7
        move.b  MENU_PAINTED(a6),d7
        cmp.b   MENU_HOT(a6),d7
        beq.s   .done
        tst.b   d7
        bmi.s   .new
        bsr.s   menu_draw_row
.new:
        move.b  MENU_HOT(a6),d7
        bmi.s   .record
        bsr.s   menu_draw_row
.record:
        tst.l   DRAW_ERROR(a6)
        bne.s   .done
        move.b  d7,MENU_PAINTED(a6)
.done:
        movem.l (sp)+,d4-d7
        rts

;------------------------------------------------------------------------------
; menu_draw_row
; Input: D4.W top row, D6.W left column, D7.W command index, A6 state.
; Output: full padded target with vertically centered text. Modifies D0-D3,
; D5, A0-A1, TEXT_BUFFER, DRAW_ERROR and CCR. Resolve dynamic labels last
; because the block trap also uses TEXT_BUFFER for its rectangle.
;------------------------------------------------------------------------------
menu_draw_row:
        lea     MENU_TOPS(a6),a0
        moveq   #0,d5
        move.b  (a0,d7.w),d5
        moveq   #INK_BLACK,d1
        cmp.b   MENU_HOT(a6),d7
        bne.s   .fill
        moveq   #INK_GREEN,d1
.fill:
        moveq   #FRAME_WIDTH,d0
        move.w  #MENU_INNER,d2
        moveq   #0,d3
        move.b  MENU_STEP(a6),d3
        bsr     dialog_block
        cmp.b   MENU_HOT(a6),d7
        bne.s   .normal
        bsr     dialog_inverse
        bra.s   .text
.normal:
        bsr     dialog_white
        tst.w   d7
        bne.s   .text
        cmpi.b  #POP_MENU_DIRECTORY,POPUP_KIND(a6)
        beq.s   .accent
        cmpi.b  #POP_MENU_ONE,POPUP_KIND(a6)
        bne.s   .text
        ; An explicit Menu association can leave Run first without
        ; making it the double-click action.
        cmpi.b  #FILE_ASK,FILE_DEFAULT(a6)
        beq.s   .text
.accent:
        moveq   #INK_GREEN,d1
        bsr     window_ink
.text:
        bsr.s   menu_label
        move.w  d6,d1
        addq.w  #BUTTON_LEFT,d1
        mulu    #CHAR_W,d1
        move.w  d4,d2
        mulu    #CHAR_H,d2
        add.w   d5,d2
        moveq   #0,d0
        move.b  MENU_STEP(a6),d0
        subi.w  #CHAR_H,d0
        lsr.w   #1,d0
        add.w   d0,d2
        move.w  (a1)+,d3
        add.w   WIN_RECT+RECT_X(a6),d1         ; menu console uses screen coordinates
        add.w   WIN_RECT+RECT_Y(a6),d2
        moveq   #IOW_SPIX,d0
        bra     window_write_at

;------------------------------------------------------------------------------
; menu_item_command
; Input: D0.B menu kind (single file, directory or multiple selection),
; D1.W validated command index, A6 state. Output: D0.L command ID.
; Modifies D0, A0 and CCR. Painting and dispatch use the same ordered list.
;------------------------------------------------------------------------------
menu_item_command:
        lea     FILE_MENU_ITEMS(a6),a0
        cmpi.b  #POP_MENU_ONE,d0
        beq.s   .read
        lea     .many(pc),a0
        cmpi.b  #POP_MENU_MANY,d0
        beq.s   .read
        lea     .folder(pc),a0
.read:
        moveq   #0,d0
        move.b  (a0,d1.w),d0
        rts
.many:
        dc.b    FILE_CUT,FILE_COPY,FILE_DELETE
.folder:
        dc.b    FOLDER_OPEN,FOLDER_FAVORITE,FILE_CUT,FILE_COPY
        dc.b    FILE_RENAME,FILE_DELETE
.end:
        even
MENU_MANY_COUNT   equ   .folder-.many
MENU_FOLDER_COUNT equ   .end-.folder

;------------------------------------------------------------------------------
; menu_label
; Input: D7.W command index, A6 state. Output: A1 borrowed counted label
; valid until the next use of TEXT_BUFFER. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
menu_label:
        moveq   #0,d0
        move.b  POPUP_KIND(a6),d0
        cmpi.b  #POP_MENU_EMPTY,d0
        beq.s   .fixed
        cmpi.b  #POP_MENU_DIRECTORY,d0
        bhi.s   .fixed
        move.w  d7,d1
        bsr.s   menu_item_command
        lea     .open(pc),a1
        cmpi.b  #FOLDER_OPEN,d0
        beq.s   .done
        lea     add_favorite_label(pc),a1
        cmpi.b  #FOLDER_FAVORITE,d0
        beq.s   .done
        bra     file_menu_label
.fixed:
        lea     unavailable_label(pc),a1
        btst    d7,MENU_DISABLED(a6)
        bne.s   .done
        lea     paste_label(pc),a1
        move.w  d7,d1
        addq.w  #1,d1
        cmp.b   CLIP_PASTE_ROW(a6),d1
        beq.s   .done
        cmpi.b  #POP_MENU_DEVICE,d0
        beq.s   .device
        cmpi.b  #POP_MENU_DEVICES,d0
        beq.s   .visibility
        lea     add_favorite_label(pc),a1
        cmpi.b  #POP_MENU_FAVORITES,d0
        beq.s   .done
        lea     .empty(pc),a1
        cmpi.b  #POP_MENU_EMPTY,d0
        beq.s   .lookup
        lea     .favorite(pc),a1
.lookup:
        move.w  d7,d1
        add.w   d1,d1
        adda.w  (a1,d1.w),a1
.done:
        rts
.device:
        move.w  SIDEBAR_TARGET(a6),d0
        bsr     device_at
        bsr     sidebar_hidden
        lea     hide_device_label(pc),a1
        move.l  a0,d1
        beq.s   .done
        lea     show_device_label(pc),a1
        rts
.visibility:
        lea     show_hidden_label(pc),a1
        tst.b   SHOW_HIDDEN(a6)
        beq.s   .done
        lea     hide_hidden_label(pc),a1
        rts
.open:  dc.w    4
        dc.b    'Open'
.empty:
        dc.w    folder_label-.empty,select_label-.empty,refresh_label-.empty
        dc.w    add_favorite_label-.empty
.favorite:
        dc.w    favorite_rename_label-.favorite,favorite_remove_label-.favorite
        dc.w    favorite_up_label-.favorite,favorite_down_label-.favorite

;------------------------------------------------------------------------------
; menu_select
; Input: A2 unselected row, D4.L index plus one, D5.W screen row, A6 state.
; Output: single selection ready for capture. Modifies D0-D3, A0-A1,
; selection, paint state and CCR. Only previously highlighted visible rows
; need erasing. selection_click also clears picks outside the viewport.
; Keep a full repaint pending if the previous paint was incomplete.
;------------------------------------------------------------------------------
menu_select:
        moveq   #0,d3
        tst.b   DRAW_PENDING(a6)
        bne     selection_click
        movem.l d4-d7/a2,-(sp)
        clr.l   DRAW_ERROR(a6)
        tst.l   SELECT_COUNT(a6)
        beq.s   .select
        bsr     window_clear_highlights
        movem.l (sp),d4-d7/a2
.select:
        moveq   #0,d3
        bsr     selection_click
        exg     d4,d5
        subq.l  #1,d5
        bsr     window_draw_entry
        bsr     window_paint_status
        tst.l   DRAW_ERROR(a6)
        bne.s   .done
        clr.b   DRAW_PENDING(a6)
.done:
        movem.l (sp)+,d4-d7/a2
        rts

;------------------------------------------------------------------------------
; menu_capture
; Input: A6 browser with a prepared menu and no temporary console.
; Output: D0.L status. On success WIN_CHANNEL receives all menu drawing
; and input. On failure the caller must run menu_cancel for partial setup.
; Modifies D0-D3, A0-A1, WIN_LIMITS, menu ownership and CCR.
;
; PE clips a secondary to the browser outline. Give a separate console to
; an inactive child so even clicks beyond the browser dismiss the menu.
; Only this job executes code. Removing the child closes its console and
; lets PE uncover the browser without removing the browser outline.
;------------------------------------------------------------------------------
menu_capture:
        bsr     window_read_limits
        tst.l   d0
        bne.s   .done
        moveq   #JOB_CURRENT,d1
        moveq   #0,d2                         ; shared entry point, no code copy
        moveq   #64,d3                        ; minimal stack for defensive exit
        lea     menu_owner_exit(pc),a1
        moveq   #SMS_CRJB,d0
        trap    #1
        tst.l   d0
        bne.s   .done
        move.l  d1,MENU_OWNER(a6)
        move.l  WIN_CHANNEL(a6),BROWSER_CH(a6)
        lea     console_name(pc),a0           ; D1 still identifies the child
        moveq   #0,d3
        moveq   #IOA_OPEN,d0
        trap    #2
        tst.l   d0
        bne.s   .done
        move.l  a0,WIN_CHANNEL(a6)
        lea     WIN_LIMITS(a6),a1
        moveq   #0,d1
        moveq   #0,d2
        moveq   #IOW_DEFW,d0
        bra     window_setup_io
.done:
        rts

;------------------------------------------------------------------------------
; menu_cancel / menu_release / menu_drop
; Input: A6 state, D0.L setup error for cancel. Output: D0.L removal status.
; Modifies D0-D3, A0-A1, menu ownership, popup, paint and status fields, CCR.
; Cancel reports the error on the browser. Release dismisses before command
; dispatch. Drop also works during partial setup or a temporary focus loss.
; Retain the owner on a removal error for app_exit to retry. Removing the
; parent job also removes any remaining descendants.
;------------------------------------------------------------------------------
menu_cancel:
        move.l  d0,STATUS_CODE(a6)
        move.b  #STATUS_SCAN_ERR,STATUS_KIND(a6)
        bsr.s   menu_release
        st      DRAW_PENDING(a6)
        rts
menu_release:
        clr.b   POPUP_KIND(a6)
        clr.b   DRAW_PENDING(a6)
menu_drop:
        moveq   #0,d0
        move.l  MENU_OWNER(a6),d1
        beq.s   .done
        move.l  BROWSER_CH(a6),WIN_CHANNEL(a6)
        moveq   #0,d3
        moveq   #SMS_FRJB,d0
        trap    #1
        tst.l   d0
        bne.s   .done
        clr.l   MENU_OWNER(a6)
        clr.l   BROWSER_CH(a6)
.done:
        rts

;------------------------------------------------------------------------------
; menu_check_focus
; Input: A6 active menu after a pointer read timeout. Output: D0.L status.
; Modifies D0-D3, D5, A0-A1 and CCR. Can enter menu_resume below.
; When SuperBASIC hides the pointer, PE can delay the outside event until
; the picked window requests a read. Probe the browser without waiting.
; While the menu is on top the browser is locked and cannot take a stroke.
; Use pointer reads only here. Screen I/O on a covered console can queue a
; background update that outlives its temporary owner.
;------------------------------------------------------------------------------
menu_check_focus:
        movea.l BROWSER_CH(a6),a0
        lea     POINTER(a6),a1
        move.l  POINTER_POS(a6),d1
        moveq   #PT_INSIDE,d2
        moveq   #0,d3
        moveq   #IOP_RPTR,d0
        trap    #3
        tst.l   d0
        beq.s   menu_resume
        cmpi.l  #ERR_NC,d0
        bne.s   .done
        moveq   #0,d0
.done:
        rts

;------------------------------------------------------------------------------
; menu_resume
; Input: A6 menu whose full-display console lost focus. Output: D0.L status.
; Modifies D0-D3, D5, A0-A1, pointer, menu ownership, paint and status, CCR.
; Drop the temporary console while covered to avoid a second Ctrl+C stop.
; Wait on the browser without polling, then rebuild only the menu.
;------------------------------------------------------------------------------
menu_resume:
        bsr     menu_drop
        tst.l   d0
        bne     .done
        move.l  POINTER_POS(a6),d1
        lea     POINTER(a6),a1
        moveq   #PT_INSIDE,d2
        moveq   #IOP_RPTR,d0
        bsr     window_setup_io
        tst.l   d0
        bne     menu_cancel
        move.l  d1,POINTER_POS(a6)

        ; Ctrl+C centers on the picked hit area. Restore the full-display
        ; menu position only on a centered, button-free return. Sample the
        ; raw button before allocating the console because PE suppresses
        ; the click that picked the browser and the user may release it.
        moveq   #0,d5
        tst.w   POINTER+PP_KEY(a6)             ; stroke and pressed bytes
        bne.s   .capture
        move.l  WIN_RECT(a6),d0                ; even width, packed X and Y
        lsr.l   #1,d0
        add.l   WIN_RECT+RECT_X(a6),d0
        cmp.l   d1,d0
        bne.s   .capture
        moveq   #0,d1
        moveq   #0,d2
        moveq   #IOP_SLNK,d0
        bsr     window_setup_io
        tst.l   d0
        bne.s   .capture
        tst.b   PE_BUTTON(a1)
        seq     d5
.capture:
        bsr     menu_capture
        tst.l   d0
        bne     menu_cancel
        tst.b   d5
        beq.s   .hover
        move.l  WIN_LIMITS(a6),d1
        lsr.l   #1,d1
        bclr    #15,d1                         ; no carry from an odd display width
        add.l   WIN_LIMITS+RECT_X(a6),d1
        moveq   #0,d2
        moveq   #IOP_SPTR,d0
        bsr     window_setup_io
        tst.l   d0
        bne.s   .hover                        ; leave the actual position intact
        move.l  d1,POINTER_POS(a6)
.hover:
        bsr     menu_pointer
        bset    #DRAW_OPEN_BIT,DRAW_PENDING(a6)
        moveq   #0,d0
.done:
        rts

;------------------------------------------------------------------------------
; menu_owner_exit
; No inputs or return. If activated externally, remove this inactive owner.
; Modifies D0, D1, D3 and CCR. SMSQ/E closes any owned console.
;------------------------------------------------------------------------------
menu_owner_exit:
        moveq   #JOB_CURRENT,d1
        moveq   #0,d3
        moveq   #SMS_FRJB,d0
        trap    #1
