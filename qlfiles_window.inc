;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_window.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; SMSQ/E browser console, character layout and mouse input.
; Trap and pointer conventions are adapted from QL Studio.
;==============================================================================

INK_BLACK       equ     0
INK_GREEN       equ     4
INK_WHITE       equ     7
SCROLL_PIXELS   equ     16                      ; one 6 px label and padding
SCROLL_THUMB_W  equ     8
SCROLL_PAPER    equ     $20                     ; black with green dot stipple
ROW_STRIPE      equ     $18181800               ; dim grey, SMSQ/E R:G:B:0
DRAG_LIST       equ     1
DRAG_DEVICES    equ     2
DRAG_FAVORITES  equ     3
DRAG_DIVIDER    equ     4
DRAG_MOVE       equ     5
DRAG_SIZE       equ     6
REFRESH_COL     equ     9
REFRESH_WIDTH   equ     3
COMPACT_LIMIT   equ     432
DIR_MARK_WIDTH  equ     2                       ; '>' and a space
SIZE_HEADER_CELLS equ   6                       ; 'Size' plus the space and sort mark
MIN_NAME_PIXELS equ     (DIR_MARK_WIDTH+8)*CHAR_W
MIN_SIDE_W      equ     80
; Minimum width for a timestamp with the compact sidebar and Size column.
TIMESTAMP_MIN_W equ     TIMESTAMP_COL_W+MIN_NAME_PIXELS+MIN_SIDE_W+COMPACT_SIZE_W+SCROLL_PIXELS
DIVIDER_WIDTH   equ     2                       ; pixels, aligned for Mode 4
STATUS_MARGIN   equ     6                       ; left inset and resize grip, in cells
BORDER_PIXELS   equ     1                       ; green browser perimeter
FRAME_WIDTH     equ     2                       ; keep vertical edges visible in Mode 8
FRAME_TICKS     equ     1                       ; also check release while the pointer is still
REPAINT_TICKS   equ     5
DOUBLE_TICKS    equ     17                      ; 283–340 ms at 60/50 Hz
EVENT_CLOSE     equ     1
KEY_F5          equ     $f8

;------------------------------------------------------------------------------
; window_open
; Input: A6 state. Output: D0.L status and, if opened, a job-owned console.
; Modifies D0-D3, A0-A1 and CCR. The window uses pixel dimensions.
;------------------------------------------------------------------------------
window_open:
        ; Minerva rejects zero dimensions before PE can set the outline.
        ; Open a small legal console there and retain SMSQ/E's empty one.
        lea     console_name(pc),a0
        tst.b   QDOS_HOST(a6)
        beq.s   .open
        lea     qdos_console_name(pc),a0
.open:
        moveq   #JOB_CURRENT,d1
        moveq   #0,d3
        moveq   #IOA_OPEN,d0
        trap    #2
        tst.l   d0
        bne.s   .done
        move.l  a0,WIN_CHANNEL(a6)
        st      WIN_OPEN(a6)
        moveq   #IOP_PINF,d0
        bsr.s   window_setup_io
        tst.l   d0
        bne.s   .done
        bsr.s   window_read_limits
        tst.l   d0
        bne.s   .done
        bsr     window_instance
        bsr.s   window_layout
        tst.l   d0
        bne.s   .done
        bsr     window_define
        tst.l   d0
        bne.s   .done
        moveq   #0,d1
        moveq   #0,d2
        moveq   #IOW_CSIZ,d0
        bra.s   window_setup_io
.done:
        rts

;------------------------------------------------------------------------------
; window_setup_io
; Input: D0 trap key, D1-D2/A1 per trap, and A6 state. Output: trap result.
; Modifies D0-D3, A0-A1 and CCR. Waits for the screen operation to complete.
;------------------------------------------------------------------------------
window_setup_io:
        moveq   #-1,d3
        movea.l WIN_CHANNEL(a6),a0
        trap    #3
        rts

;------------------------------------------------------------------------------
; window_read_limits
; Input: A6 state with primary console open. Output: D0.L status and
; WIN_LIMITS on success. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
window_read_limits:
        lea     WIN_LIMITS(a6),a1
        moveq   #0,d2
        moveq   #IOP_FLIM,d0
        bra.s   window_setup_io

;------------------------------------------------------------------------------
; window_layout
; Input: A6 state with FLIM rectangle. Output: D0 status and window geometry.
; Modifies D0-D3, A0-A1 and CCR. Center when margins fit, using an even X.
;------------------------------------------------------------------------------
window_layout:
        lea     WIN_LIMITS(a6),a0
        lea     WIN_RECT(a6),a1
        move.w  PREF_RECT+RECT_W(a6),d0
        move.w  RECT_W(a0),d1
        move.w  #MIN_COLS*CHAR_W,d2
        move.w  #DEFAULT_WIN_W,d3
        bsr     window_dimension
        andi.w  #$fffe,d0
        cmp.w   d2,d0
        blo     .too_small
        move.w  d0,RECT_W(a1)
        divu    #CHAR_W,d0
        move.w  d0,WIN_COLS(a6)

        move.w  PREF_RECT+RECT_H(a6),d0
        move.w  RECT_H(a0),d1
        move.w  #MIN_ROWS*CHAR_H,d2
        move.w  #DEFAULT_WIN_H,d3
        bsr     window_dimension
        cmp.w   d2,d0
        blo     .too_small
        divu    #CHAR_H,d0
        move.w  d0,WIN_ROWS(a6)
        move.w  d0,d1
        subi.w  #BODY_ROW+FOOTER_ROWS,d1
        move.w  d1,VISIBLE_ROWS(a6)
        mulu    #CHAR_H,d0
        move.w  d0,RECT_H(a1)

        move.w  RECT_W(a0),d0
        sub.w   RECT_W(a1),d0
        move.w  RECT_X(a0),d1
        move.w  PREF_RECT+RECT_X(a6),d2
        btst    #0,PREF_ORIGIN(a6)
        bsr     window_origin
        andi.w  #$fffe,d2
        cmp.w   d1,d2
        bge.s   .save_x
        move.w  d1,d2
.save_x:
        move.w  d2,RECT_X(a1)
        move.w  RECT_H(a0),d0
        sub.w   RECT_H(a1),d0
        move.w  RECT_Y(a0),d1
        move.w  PREF_RECT+RECT_Y(a6),d2
        btst    #1,PREF_ORIGIN(a6)
        bsr     window_origin
        move.w  d2,RECT_Y(a1)

        move.w  #DEFAULT_SIDE_W,SIDE_WIDTH(a6)
        move.w  #TIMESTAMP_COL_W,d2
        cmpi.w  #COMPACT_LIMIT,RECT_W(a1)
        bhs.s   .date_width
        move.w  #COMPACT_SIDE_W,SIDE_WIDTH(a6)
.date_width:
        ; Keep space for the sidebar and clipped folder names at minimum width.
        cmpi.w  #TIMESTAMP_MIN_W,RECT_W(a1)
        bhs.s   .columns
        move.w  #NARROW_DATE_W,d2
.columns:
        moveq   #0,d0
        move.w  RECT_W(a1),d0
        subi.w  #SCROLL_PIXELS,d0
        sub.w   d2,d0
        move.w  d0,DATE_X(a6)
        addq.w  #5,d0
        divu    #CHAR_W,d0
        move.w  d0,DATE_COL(a6)
        move.w  PREF_SIDE(a6),d1
        bne.s   .clamp_side
        move.w  SIDE_WIDTH(a6),d1
.clamp_side:
        bsr.s   window_side_width
        move.w  d1,SIDE_WIDTH(a6)
        moveq   #0,d0
        move.w  d1,d0
        addq.w  #6,d0
        divu    #CHAR_W,d0
        move.w  d0,NAME_COL(a6)
        bsr.s   window_size_layout
        bsr     sidebar_layout
        moveq   #0,d0
        rts
.too_small:
        moveq   #ERR_ORNG,d0
        rts

;------------------------------------------------------------------------------
; window_side_width
; Input: D1.W requested width, A6 state with window width and DATE_X set.
; Output: D1.W even sidebar width for both preview and layout. Modifies
; D0 and CCR. Reserve a fixed Size column regardless of directory contents.
;------------------------------------------------------------------------------
window_side_width:
        move.w  DATE_X(a6),d0
        cmpi.w  #COMPACT_LIMIT,WIN_RECT+RECT_W(a6)
        blo.s   .compact
        subi.w  #DEFAULT_SIZE_W+MIN_NAME_PIXELS,d0
        bra.s   .limits
.compact:
        subi.w  #COMPACT_SIZE_W+MIN_NAME_PIXELS,d0
.limits:
        cmpi.w  #MIN_SIDE_W,d0
        bhs.s   .minimum
        moveq   #MIN_SIDE_W,d0
.minimum:
        cmpi.w  #MIN_SIDE_W,d1
        bhs.s   .maximum
        moveq   #MIN_SIDE_W,d1
.maximum:
        cmp.w   d0,d1
        bls.s   .align
        move.w  d0,d1
.align:
        andi.w  #$fffe,d1
        rts

;------------------------------------------------------------------------------
; window_measure_size / window_size_layout
; Input: A6 state. Measure also takes D0.L largest known file size in the
; new directory. Output: cached size width and updated Size and Name
; boundaries. Modifies D0-D3, A0-A1 and CCR. Use the actual formatter once
; per load so commas count and off-screen rows fit. Keep a blank cell
; between Name and Size and room for the sort mark.
;------------------------------------------------------------------------------
window_measure_size:
        lea     TEXT_BUFFER(a6),a1
        bsr     format_size
        lea     TEXT_BUFFER(a6),a0
        suba.l  a0,a1
        move.w  a1,FILE_SIZE_CHARS(a6)

window_size_layout:
        moveq   #0,d0
        move.w  DATE_X(a6),d0
        subq.w  #3,d0
        divu    #CHAR_W,d0
        move.w  d0,SIZE_COL(a6)
        move.w  FILE_SIZE_CHARS(a6),d1
        cmpi.w  #SIZE_HEADER_CELLS,d1
        bhs.s   .start
        moveq   #SIZE_HEADER_CELLS,d1
.start:
        sub.w   d1,d0
        move.w  d0,d1
        mulu    #CHAR_W,d1
        move.w  d1,SIZE_X(a6)
        subq.w  #1,d0
        move.w  d0,NAME_LIMIT(a6)
        rts

INSTANCE_STEP   equ     2*CHAR_H

;------------------------------------------------------------------------------
; window_instance
; Input: A6 state with display limits and original EXEC stack. Output: override
; startup preferences only for a Ctrl-N job with no inherited channels.
; Modifies D0-D3, A0-A1 and CCR. window_layout still enforces display limits.
;------------------------------------------------------------------------------
window_instance:
        lea     APP_STATE(a6),a0
        tst.w   (a0)+
        bne.s   .done
        moveq   #0,d0
        move.b  HOME_OVERRIDE(a6),d0
        addi.w  #INSTANCE_LEN,d0
        cmp.w   (a0)+,d0
        bne.s   .done
        bsr     instance_tag
        cmp.l   (a0)+,d0
        bne.s   .done
        move.b  #3,PREF_ORIGIN(a6)
        lea     PREF_RECT(a6),a1
        move.l  (a0)+,(a1)
        move.l  (a0),RECT_X(a1)
        lea     WIN_LIMITS(a6),a0

        ; Leave a gap between adjacent windows and stagger the other
        ; axis too. Try right, left, below and above before overlapping.
        moveq   #0,d3
        bsr.s   window_instance_axis
        addq.l  #2,a0                          ; address adds preserve Z
        addq.l  #2,a1
        bne.s   .shift
        bsr.s   window_instance_axis
        bne.s   .shift_x

        ; A full-screen parent leaves no room to move. Free a title
        ; row and a strip on the left, subject to the layout minimums.
        move.l  WIN_LIMITS(a6),d0
        cmp.l   PREF_RECT(a6),d0
        bne.s   .stagger
        subi.w  #CHAR_H,(a1)
        subi.w  #INSTANCE_STEP,PREF_RECT+RECT_W(a6)
.stagger:
        moveq   #INSTANCE_STEP,d3
        bsr.s   window_instance_axis
.shift_x:
        subq.l  #2,a0
        subq.l  #2,a1
.shift:
        moveq   #INSTANCE_STEP,d3
        bra.s   window_instance_axis
.done:
        rts

;------------------------------------------------------------------------------
; window_instance_axis
; Input: A0 display and A1 preferred rectangle at width or height. D3.W zero
; for adjacent placement, otherwise maximum stagger. Output: updates origin,
; Z clear if moved. Modifies D0-D2 and CCR. Prefer increasing coordinates.
;------------------------------------------------------------------------------
window_instance_axis:
        move.w  RECT_X(a1),d1
        sub.w   RECT_X(a0),d1                   ; space before window
        move.w  (a0),d0
        sub.w   (a1),d0
        sub.w   d1,d0                           ; space after window
        move.w  d3,d2
        beq.s   .fit
        cmp.w   d2,d0
        bge.s   .forward
        cmp.w   d2,d1
        bge.s   .back
        move.w  d0,d2
        cmp.w   d1,d0
        bge.s   .forward
        move.w  d1,d2
        bra.s   .back
.fit:
        move.w  (a1),d2
        addq.w  #OUTER_MARGIN,d2
        cmp.w   d2,d0
        bge.s   .forward
        cmp.w   d2,d1
        bge.s   .back
        moveq   #0,d2
        rts
.back:
        neg.w   d2
.forward:
        add.w   d2,RECT_X(a1)
        tst.w   d2
        rts

;------------------------------------------------------------------------------
; window_dimension
; Input: D0.W desired size (zero for default), D1.W available, D2.W min,
; D3.W default. Output: D0.L size, which may be below minimum if the entire
; display is too small. Modifies D0 and CCR.
;------------------------------------------------------------------------------
window_dimension:
        andi.l  #$ffff,d0
        bne.s   window_clamp_dimension
        move.w  d3,d0
        cmp.w   d3,d1
        bhs.s   .done
        move.w  d1,d0
        sub.w   d2,d0
        cmpi.w  #2*OUTER_MARGIN,d0
        blo.s   .no_margin
        cmp.w   d2,d1
        blo.s   .no_margin
        move.w  d1,d0
        subi.w  #2*OUTER_MARGIN,d0
        rts
.no_margin:
        move.w  d1,d0
        rts
.done:
        rts

;------------------------------------------------------------------------------
; window_clamp_dimension
; Input: D0.W signed requested size, D1.W capacity, D2.W minimum.
; Output: D0.W clamped size. Preserves other registers and modifies CCR.
;------------------------------------------------------------------------------
window_clamp_dimension:
        cmp.w   d2,d0
        bge.s   .maximum
        move.w  d2,d0
.maximum:
        cmp.w   d1,d0
        bls.s   .done
        move.w  d1,d0
.done:
        rts

;------------------------------------------------------------------------------
; window_origin / window_clamp_origin
; Input: D0.W free space after sizing, D1.W display origin, D2.W requested
; origin, Z set to center when using window_origin. Output: D2.W constrained
; origin. Modifies D0, D2 and CCR. D1 stays the display origin.
;------------------------------------------------------------------------------
window_origin:
        bne.s   window_clamp_origin
        lsr.w   #1,d0
        add.w   d1,d0
        move.w  d0,d2
        rts
window_clamp_origin:
        cmp.w   d1,d2
        bge.s   .maximum
        move.w  d1,d2
.maximum:
        add.w   d1,d0
        cmp.w   d0,d2
        ble.s   .done
        move.w  d0,d2
.done:
        rts

;------------------------------------------------------------------------------
; window_define
; Input: A6 browser with calculated WIN_RECT. Output: D0.L status.
; Set matching hit and drawing areas on startup or a geometry change.
; Modifies D0-D3, A0-A1 and CCR. PE owns the screen save area for the outline.
;------------------------------------------------------------------------------
window_define:
        lea     WIN_RECT(a6),a1
        moveq   #0,d1
        moveq   #0,d2
        moveq   #IOP_OUTL,d0
        bsr     window_setup_io
        tst.l   d0
        bne.s   .done
        lea     WIN_RECT(a6),a1
        moveq   #0,d1
        moveq   #0,d2
        moveq   #IOW_DEFW,d0
        bra     window_setup_io
.done:
        rts

;------------------------------------------------------------------------------
; window_geometry_apply
; Input: D0.W drag kind (zero to fit a changed display without saving),
; D1.W requested sidebar width, A1 proposed window rectangle, A6 state.
; Output: applies the layout and saves any requested preference.
; Modifies D0-D3, A0-A1 and CCR. Restores the previous layout if PE rejects
; the new rectangle.
;------------------------------------------------------------------------------
window_geometry_apply:
        move.l  d4,-(sp)
        move.w  d0,d4
        move.l  WIN_RECT(a6),-(sp)
        move.l  WIN_RECT+RECT_X(a6),-(sp)
        move.w  SIDE_WIDTH(a6),-(sp)
        move.w  d1,PREF_SIDE(a6)
        move.l  (a1),PREF_RECT(a6)
        move.l  RECT_X(a1),PREF_RECT+RECT_X(a6)
        move.b  #3,PREF_ORIGIN(a6)
        bsr     window_layout
        tst.l   d0
        bne.s   .restore
        cmpi.w  #DRAG_DIVIDER,d4
        beq.s   .commit
        bsr     window_define
        tst.l   d0
        bne.s   .restore
.commit:
        addq.l  #8,sp
        addq.l  #2,sp
        moveq   #0,d0
        bsr     window_scroll_list
        moveq   #0,d0
        bsr     window_scroll_devices
        clr.l   CLICK_ROW(a6)
        st      DRAW_PENDING(a6)
        moveq   #0,d0
        tst.w   d4
        beq.s   .return
        move.w  d4,d0
        bsr     config_update
        bra.s   .return
.restore:
        move.l  d0,STATUS_CODE(a6)
        move.b  #STATUS_SCAN_ERR,STATUS_KIND(a6)
        move.w  (sp)+,PREF_SIDE(a6)
        move.l  (sp)+,PREF_RECT+RECT_X(a6)
        move.l  (sp)+,PREF_RECT(a6)
        bsr     window_layout
        cmpi.w  #DRAG_DIVIDER,d4
        beq.s   .redraw
        bsr     window_define
.redraw:
        st      DRAW_PENDING(a6)
.return:
        move.l  (sp)+,d4
        rts

;------------------------------------------------------------------------------
; window_fit_display
; Input: A6 state with fresh WIN_LIMITS. Output: D0.L status. Modifies
; D0-D3, A0-A1 and CCR. If a smaller display cuts off any of the current
; rectangle, fit it before dragging so both the frame and Escape have
; a valid starting rectangle.
;------------------------------------------------------------------------------
window_fit_display:
        lea     WIN_LIMITS(a6),a0
        cmpi.w  #MIN_COLS*CHAR_W,RECT_W(a0)
        blo.s   .too_small
        cmpi.w  #MIN_ROWS*CHAR_H,RECT_H(a0)
        blo.s   .too_small
        lea     WIN_RECT(a6),a1
        move.w  RECT_X(a1),d0
        sub.w   RECT_X(a0),d0
        bmi.s   .fit
        add.w   RECT_W(a1),d0
        cmp.w   RECT_W(a0),d0
        bhi.s   .fit
        move.w  RECT_Y(a1),d0
        sub.w   RECT_Y(a0),d0
        bmi.s   .fit
        add.w   RECT_H(a1),d0
        cmp.w   RECT_H(a0),d0
        bhi.s   .fit
        moveq   #0,d0
        rts
.fit:
        moveq   #0,d0
        move.w  SIDE_WIDTH(a6),d1
        bra     window_geometry_apply
.too_small:
        moveq   #ERR_ORNG,d0
        rts

;------------------------------------------------------------------------------
; window_frame_drag
; Input: D0.W DRAG_MOVE, DRAG_SIZE or DRAG_DIVIDER, A6 state after a Hit. Output: D0.L
; zero to continue or a restore error. Modifies D0-D3, A0-A1 and CCR.
; Move and size use a screen-sized console with PE-owned save areas.
; The divider uses one window-relative XOR strip in the existing console.
; Apply on mouse release or a second joystick Hit.
; Escape restores the original window without saving the proposed layout.
;------------------------------------------------------------------------------
window_frame_drag:
        movem.l d4-d7/a3-a5,-(sp)
        lea     -2*RECT_SIZE(sp),sp
        movea.l sp,a4                          ; proposed rectangle
        lea     RECT_SIZE(sp),a5               ; last displayed rectangle
        move.w  d0,d4
        move.l  POINTER_POS(a6),d5             ; pointer at grab
        move.l  d5,d6                          ; most recent pointer position
        moveq   #0,d7                          ; bit 0: XOR mode, bit 1: guide drawn
        moveq   #0,d1
        moveq   #0,d2                          ; get the documented PE linkage, read-only
        moveq   #IOP_SLNK,d0
        bsr     window_setup_io
        tst.l   d0
        bne     .error
        movea.l a1,a3
        tst.b   PE_BUTTON(a3)                  ; held mouse takes priority even with -j
        bne.s   .limits
        tst.b   JOYSTICK(a6)
        beq     .done
        bset    #2,d7                          ; Fire / Space toggles the grab
.limits:
        bsr     window_read_limits
        tst.l   d0
        bne     .error
        bsr     window_fit_display
        tst.l   d0
        bne     .error
        move.l  d5,d1
        movea.l a4,a1
        bsr     window_frame_target
        btst    #2,d7
        bne     .expand                        ; show the grab before the first move
.read:
        movea.l WIN_CHANNEL(a6),a0
        lea     POINTER(a6),a1
        move.l  d6,d1
        moveq   #PT_STROKE+PT_MOVE,d2
        moveq   #FRAME_TICKS,d3
        moveq   #IOP_RPTR,d0
        trap    #3
        tst.l   d0
        beq.s   .key
        cmpi.l  #ERR_NC,d0
        bne     .error
        bra.s   .pointer
.key:
        cmpi.b  #KEY_ESCAPE,POINTER+PP_KEY(a6)
        beq     .cancel
        btst    #2,d7
        beq.s   .pointer
        cmpi.b  #KEY_HIT,POINTER+PP_KEY(a6)
        bne.s   .pointer
        movea.l a4,a1
        bsr     window_frame_target            ; include movement on the final Hit
        bra     .release
.pointer:
        cmp.l   d6,d1
        beq.s   .button
        move.l  d1,d6
        movea.l a4,a1
        bsr     window_frame_target
.button:
        btst    #2,d7
        bne.s   .compare                       ; joystick frame is already visible
        ; OUTL can suppress the reported Hit until release. The raw mouse
        ; state also works outside the old window, where RPTR omits buttons.
        tst.b   PE_BUTTON(a3)
        beq     .release
        btst    #0,d7
        bne.s   .compare
        cmpi.w  #DRAG_DIVIDER,d4
        bne.s   .window
        move.w  RECT_X(a4),d0
        cmp.w   SIDE_WIDTH(a6),d0
        beq     .read
        bra.s   .invert
.window:
        move.l  (a4),d0
        cmp.l   WIN_RECT(a6),d0
        bne.s   .expand
        move.l  RECT_X(a4),d0
        cmp.l   WIN_RECT+RECT_X(a6),d0
        beq     .read
.expand:
        cmpi.w  #DRAG_DIVIDER,d4
        beq.s   .invert
        lea     WIN_LIMITS(a6),a1
        moveq   #0,d1
        moveq   #0,d2
        moveq   #IOP_OUTL,d0
        bsr     window_setup_io
        tst.l   d0
        bne.s   .error
.invert:
        bset    #0,d7
        moveq   #-1,d1                         ; invert the background pixels
        bsr     window_frame_mode
        tst.l   d0
        bne.s   .error
        bra.s   .draw
.compare:
        move.l  (a4),d0
        cmp.l   (a5),d0
        bne.s   .redraw
        move.l  RECT_X(a4),d0
        cmp.l   RECT_X(a5),d0
        beq     .read
.redraw:
        bsr.s   .erase
        tst.l   d0
        bne.s   .error
.draw:
        movea.l a4,a1
        bsr     window_frame_toggle
        tst.l   d0
        bne.s   .error
        move.l  (a4),(a5)
        move.l  RECT_X(a4),RECT_X(a5)
        bset    #1,d7
        bra     .read

; Erase the last frame at A5 if present. D7 tracks ownership of the pixels.
.erase:
        moveq   #0,d0
        bclr    #1,d7
        beq.s   .erased
        movea.l a5,a1
        bsr     window_frame_toggle
.erased:
        rts

.release:
        moveq   #1,d5                          ; commit after restoring normal draw mode
        bra.s   .finish
.cancel:
        moveq   #0,d5
        bra.s   .finish
.error:
        move.l  d0,d5
.finish:
        bsr.s   .erase
        tst.l   d0
        beq.s   .restore_mode
        move.l  d0,d5
.restore_mode:
        btst    #0,d7
        beq.s   .apply
        moveq   #0,d1
        bsr     window_frame_mode
        tst.l   d0
        beq.s   .apply
        move.l  d0,d5
.apply:
        tst.l   d5
        ble.s   .restore
        cmpi.w  #DRAG_DIVIDER,d4
        bne.s   .window_change
        move.w  RECT_X(a4),d1
        cmp.w   SIDE_WIDTH(a6),d1
        beq.s   .done
        lea     WIN_RECT(a6),a1
        bra.s   .commit
.window_change:
        move.l  (a4),d0
        cmp.l   WIN_RECT(a6),d0
        bne.s   .changed
        move.l  RECT_X(a4),d0
        cmp.l   WIN_RECT+RECT_X(a6),d0
        beq.s   .restore
.changed:
        move.w  SIDE_WIDTH(a6),d1
        movea.l a4,a1
.commit:
        move.w  d4,d0
        bsr     window_geometry_apply
        bra.s   .done
.restore:
        tst.l   d5
        bpl.s   .restore_window
        move.l  d5,STATUS_CODE(a6)
        move.b  #STATUS_SCAN_ERR,STATUS_KIND(a6)
        st      DRAW_PENDING(a6)
.restore_window:
        cmpi.w  #DRAG_DIVIDER,d4
        beq.s   .done
        btst    #0,d7
        beq.s   .done
        st      DRAW_PENDING(a6)
        bsr     window_define
        tst.l   d0
        bne.s   .return
.done:
        moveq   #0,d0
.return:
        lea     2*RECT_SIZE(sp),sp
        movem.l (sp)+,d4-d7/a3-a5
        rts

;------------------------------------------------------------------------------
; window_frame_target
; Input: D1.L latest absolute pointer, D4.W drag kind, D5.L absolute grab,
; A1 output rectangle, A6 state. Output: frame matching the final layout.
; Modifies D0-D3, A0 and CCR. Resize keeps the upper-left corner fixed.
;------------------------------------------------------------------------------
window_frame_target:
        move.l  WIN_RECT(a6),(a1)
        move.l  WIN_RECT+RECT_X(a6),RECT_X(a1)
        move.l  d5,d2
        move.w  d1,d3
        sub.w   d2,d3                          ; y delta
        swap    d1
        swap    d2
        sub.w   d2,d1                          ; x delta
        cmpi.w  #DRAG_DIVIDER,d4
        bne.s   .window
        add.w   SIDE_WIDTH(a6),d1
        bgt.s   .positive
        moveq   #0,d1                          ; clamp signed drag before unsigned layout
.positive:
        bsr     window_side_width
        bra     window_divider_rect
.window:
        lea     WIN_LIMITS(a6),a0
        cmpi.w  #DRAG_SIZE,d4
        beq.s   .size
        move.w  RECT_X(a1),d2
        add.w   d1,d2
        move.w  RECT_W(a0),d0
        sub.w   RECT_W(a1),d0
        move.w  RECT_X(a0),d1
        bsr     window_clamp_origin
        andi.w  #$fffe,d2
        move.w  d2,RECT_X(a1)
        move.w  RECT_Y(a1),d2
        add.w   d3,d2
        move.w  RECT_H(a0),d0
        sub.w   RECT_H(a1),d0
        move.w  RECT_Y(a0),d1
        bsr     window_clamp_origin
        move.w  d2,RECT_Y(a1)
        rts
.size:
        move.w  RECT_W(a1),d0
        add.w   d1,d0
        move.w  RECT_W(a0),d1
        add.w   RECT_X(a0),d1
        sub.w   RECT_X(a1),d1
        move.w  #MIN_COLS*CHAR_W,d2
        bsr     window_clamp_dimension
        andi.w  #$fffe,d0
        move.w  d0,RECT_W(a1)
        moveq   #0,d0
        move.w  RECT_H(a1),d0
        add.w   d3,d0
        move.w  RECT_H(a0),d1
        add.w   RECT_Y(a0),d1
        sub.w   RECT_Y(a1),d1
        move.w  #MIN_ROWS*CHAR_H,d2
        bsr     window_clamp_dimension
        divu    #CHAR_H,d0
        mulu    #CHAR_H,d0
        move.w  d0,RECT_H(a1)
        rts

;------------------------------------------------------------------------------
; window_frame_toggle
; Input: D4.W drag kind, A1 screen frame or window-relative divider,
; A6 state with XOR enabled. Output: D0.L status. Modifies D0-D3, A0-A1
; and CCR. Exclude corners from vertical edges to invert each pixel once.
;------------------------------------------------------------------------------
window_frame_toggle:
        cmpi.w  #DRAG_DIVIDER,d4
        beq     .block
        movem.l d4-d5/a2,-(sp)
        lea     -4*RECT_SIZE(sp),sp
        movea.l sp,a2
        move.w  RECT_W(a1),d0
        move.w  RECT_H(a1),d1
        move.w  RECT_X(a1),d2
        move.w  RECT_Y(a1),d3
        sub.w   WIN_LIMITS+RECT_X(a6),d2
        sub.w   WIN_LIMITS+RECT_Y(a6),d3
        move.w  d0,RECT_W(a2)                  ; top
        move.w  #FRAME_WIDTH,RECT_H(a2)
        move.w  d2,RECT_X(a2)
        move.w  d3,RECT_Y(a2)
        move.w  d0,RECT_SIZE+RECT_W(a2)        ; bottom
        move.w  #FRAME_WIDTH,RECT_SIZE+RECT_H(a2)
        move.w  d2,RECT_SIZE+RECT_X(a2)
        move.w  d3,d4
        add.w   d1,d4
        subq.w  #FRAME_WIDTH,d4
        move.w  d4,RECT_SIZE+RECT_Y(a2)
        subq.w  #2*FRAME_WIDTH,d1
        addq.w  #FRAME_WIDTH,d3
        move.w  #FRAME_WIDTH,2*RECT_SIZE+RECT_W(a2) ; left
        move.w  d1,2*RECT_SIZE+RECT_H(a2)
        move.w  d2,2*RECT_SIZE+RECT_X(a2)
        move.w  d3,2*RECT_SIZE+RECT_Y(a2)
        add.w   d0,d2
        subq.w  #FRAME_WIDTH,d2
        move.w  #FRAME_WIDTH,3*RECT_SIZE+RECT_W(a2) ; right
        move.w  d1,3*RECT_SIZE+RECT_H(a2)
        move.w  d2,3*RECT_SIZE+RECT_X(a2)
        move.w  d3,3*RECT_SIZE+RECT_Y(a2)
        moveq   #4,d4
.toggle:
        bsr.s   .edge
        tst.l   d0
        bne.s   .failure
        addq.l  #RECT_SIZE,a2
        subq.w  #1,d4
        bne.s   .toggle
        bra.s   .done
.failure:
        move.l  d0,d5
.undo:
        cmpa.l  sp,a2
        beq.s   .failed
        subq.l  #RECT_SIZE,a2
        bsr.s   .edge
        bra.s   .undo
.failed:
        move.l  d5,d0
.done:
        lea     4*RECT_SIZE(sp),sp
        movem.l (sp)+,d4-d5/a2
        rts

; A2 holds one edge rectangle. D0 returns the block trap status.
.edge:
        movea.l a2,a1
.block:
        moveq   #INK_WHITE,d1
        moveq   #IOW_BLOK,d0
        bra     window_setup_io

;------------------------------------------------------------------------------
; window_frame_mode
; Input: D1.W overwrite mode, A6 state. Output: D0.L console status.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
window_frame_mode:
        moveq   #IOW_SOVA,d0
        bra     window_setup_io

;------------------------------------------------------------------------------
; window_event
; Input: A6 state. Output: D0.L zero to continue, EVENT_CLOSE to close, or
; a negative PE error. Modifies D0-D3, A0-A1 and CCR. Navigation errors
; are displayed by the application and leave the event loop running.
;------------------------------------------------------------------------------
window_event:
        movem.l d4-d7/a2,-(sp)
        movea.l WIN_CHANNEL(a6),a0
        lea     POINTER(a6),a1
        moveq   #-1,d1
        moveq   #PT_STROKE,d2
        moveq   #-1,d3
        tst.b   DRAW_PENDING(a6)
        beq.s   .scan_tick
        moveq   #REPAINT_TICKS,d3
.scan_tick:
        tst.l   SCAN_DRIVERS+VEC_DATA(a6)
        beq.s   .check_click
        moveq   #1,d3
.check_click:
        tst.l   CLICK_ROW(a6)
        beq.s   .read
        moveq   #DOUBLE_TICKS,d3
.read:
        cmpi.b  #POP_MENU_LAST,POPUP_KIND(a6)
        bhi.s   .check_drag
        tst.b   POPUP_KIND(a6)
        beq.s   .check_drag
        move.l  POINTER_POS(a6),d1
        moveq   #PT_STROKE+PT_MOVE,d2           ; other windows keep their clicks
        bra.s   .read_pointer
.check_drag:
        tst.b   SCROLL_DRAG(a6)
        beq.s   .read_pointer
        move.l  POINTER_POS(a6),d1
        moveq   #PT_STROKE+PT_RELEASE+PT_MOVE+PT_OUTSIDE,d2
.read_pointer:
        moveq   #IOP_RPTR,d0
        trap    #3
        move.l  d1,POINTER_POS(a6)
        move.l  CLICK_ROW(a6),d7
        clr.l   CLICK_ROW(a6)
        cmpi.l  #ERR_NC,d0
        beq     .continue
        tst.l   d0
        bne     .done
        moveq   #0,d6
        move.b  POINTER+PP_KEY(a6),d6
        tst.b   POPUP_KIND(a6)
        beq.s   .normal
        bsr     popup_event
        bra     .done
.normal:
        cmpi.b  #KEY_ESCAPE,d6
        bne.s   .drag_check
        tst.b   SCROLL_DRAG(a6)
        beq     .close
        clr.b   SCROLL_DRAG(a6)
        bra     .continue
.drag_check:
        tst.b   SCROLL_DRAG(a6)
        bne     .drag
        cmpi.b  #KEY_CTRL_N,d6
        bne.s   .refresh_test
        bsr     file_new_instance
        bra     .continue
.refresh_test:
        cmpi.b  #KEY_F5,d6
        beq     .refresh
        ; CTL1 also generates cursor strokes as PTR_GEN moves the pointer.
        ; In joystick mode, leave plain Up/Down to PE in the browser only.
        tst.b   JOYSTICK(a6)
        bne.s   .page_keys
        cmpi.b  #KEY_UP,d6
        beq     .list_up
        cmpi.b  #KEY_DOWN,d6
        beq     .list_down
.page_keys:
        cmpi.b  #KEY_PAGE_UP,d6
        beq     .page_up
        cmpi.b  #KEY_PAGE_DOWN,d6
        beq     .page_down
        cmpi.b  #KEY_HIT,d6
        bne.s   .right_test
        moveq   #7,d1
        bsr     window_keyrow
        move.b  d1,d6
        lsl.w   #8,d6                          ; retain modifiers above the stroke
        move.b  #KEY_HIT,d6
        btst    #8+MOD_CTRL,d6
        beq.s   .hit_test
        moveq   #4,d1                           ; A is row 4, bit 4
        bsr     window_keyrow
        btst    #4,d1
        beq.s   .hit_test
        bsr     selection_all
        bra     .continue
.right_test:
        cmpi.b  #KEY_DO,d6
        bne     .continue
.hit_test:
        move.l  POINTER+PP_CHID(a6),d0
        cmp.l   WIN_CHANNEL(a6),d0
        bne     .continue
        moveq   #0,d4
        moveq   #0,d5
        move.w  POINTER+PP_X(a6),d4
        move.w  POINTER+PP_Y(a6),d5
        divu    #CHAR_W,d4
        divu    #CHAR_H,d5
        cmp.w   WIN_COLS(a6),d4
        bhs     .continue
        cmpi.b  #KEY_DO,d6
        bne.s   .left_hit
        cmpi.w  #LOCATION_ROW,d5
        beq.s   .location_menu
        move.w  POINTER+PP_X(a6),d0
        cmp.w   SIDE_WIDTH(a6),d0
        blo     .sidebar_hit
        bra     .listing
.location_menu:
        cmpi.w  #LOCATION_COL,d4
        blo     .continue
        tst.w   CURRENT_PATH(a6)
        beq     .continue
        suba.l  a2,a2                           ; use the directory menu
        bra     .context
.left_hit:
        tst.w   d5
        bne.s   .toolbar
        move.w  WIN_COLS(a6),d0
        subi.w  #CLOSE_WIDTH+2,d0
        sub.w   d0,d4
        cmpi.w  #CLOSE_WIDTH,d4
        blo     .close
        addq.w  #8,d4                          ; [Path] begins 8 cells left of [X]
        cmpi.w  #6,d4
        blo     .edit_location
        addq.w  #8,d4                          ; [Apps] is left of [Path]
        cmpi.w  #6,d4
        blo.s   .apps
        moveq   #DRAG_MOVE,d0
        bra     .start_frame
.apps:
        bsr     apps_manage
        bra     .continue
.toolbar:
        cmpi.w  #LOCATION_ROW,d5
        bne.s   .panes
        cmpi.w  #LOCATION_COL,d4
        bhs.s   .breadcrumb
        cmpi.w  #UP_COL,d4
        blo.s   .history
        bsr     app_parent
        bra     .continue
.history:
        moveq   #-1,d0
        cmpi.w  #FORWARD_COL,d4
        blo.s   .step_history
        moveq   #1,d0
.step_history:
        bsr     navigation_step
        bra     .continue
.breadcrumb:
        bsr     window_breadcrumb_hit
        tst.w   d0
        bmi.s   .edit_location
        bsr     navigation_crumb
        bra     .continue
.edit_location:
        bsr     popup_location
        bra     .continue
.panes:
        move.w  WIN_ROWS(a6),d1
        subq.w  #FOOTER_ROWS,d1
        cmp.w   d5,d1
        bne.s   .divider_hit
        move.w  WIN_COLS(a6),d0
        subq.w  #4,d0
        cmp.w   d0,d4
        blo     .space_unit
        moveq   #DRAG_SIZE,d0
.start_frame:
        bsr     window_frame_drag
        tst.l   d0
        bne     .done
        bra     .continue
.space_unit:
        ; Only change a visible readout. A filename or warning takes priority.
        tst.l   SECTORS_TOTAL(a6)
        beq     .continue
        tst.b   STATUS_KIND(a6)
        bne     .continue
        tst.l   SCAN_DRIVERS+VEC_DATA(a6)
        bne     .continue
        cmpi.l  #1,SELECT_COUNT(a6)
        beq     .continue
        ; Stage the choice shown by this window before the locked re-read.
        move.b  SPACE_UNIT(a6),d0
        addq.b  #1,d0
        cmpi.b  #SPACE_AUTO,d0
        bls.s   .save_unit
        moveq   #SPACE_SECTORS,d0
.save_unit:
        move.b  d0,CONFIG_TARGET(a6)
        moveq   #CONFIG_SPACE,d0
        bsr     config_update
        bra     .continue
.divider_hit:
        move.w  POINTER+PP_X(a6),d0
        sub.w   SIDE_WIDTH(a6),d0
        cmpi.w  #DIVIDER_WIDTH+2,d0
        bhs.s   .choose_pane
        cmpi.w  #HEADER_ROW,d5
        blo     .continue
        moveq   #DRAG_DIVIDER,d0
        bra.s   .start_frame
.choose_pane:
        move.w  POINTER+PP_X(a6),d0
        cmp.w   SIDE_WIDTH(a6),d0
        bhs     .listing
.sidebar_hit:
        cmpi.w  #HEADER_ROW,d5
        bne.s   .section
        cmpi.b  #KEY_DO,d6
        bne     .continue
        tst.w   CURRENT_PATH(a6)
        beq     .continue
        moveq   #POP_MENU_FAVORITES,d2
        bra     .sidebar_menu
.section:
        cmpi.w  #FAV_BODY_ROW,d5
        blo     .continue
        move.w  SIDE_DEV_ROW(a6),d1
        subq.w  #1,d1
        cmp.w   d1,d5
        blo.s   .favorite_body
        bhi.s   .device_body
        cmpi.b  #KEY_DO,d6
        beq.s   .device_heading
        subi.w  #REFRESH_COL,d4
        cmpi.w  #REFRESH_WIDTH,d4
        bhs     .continue
.refresh:
        ; Reload the open listing first so its repaint cannot clear a
        ; subsequent settings or discovery error. No path is a no-op.
        bsr     app_reload
        bsr     config_reload_devices
        bra     .continue
.device_heading:
        moveq   #POP_MENU_DEVICES,d2
        bra.s   .sidebar_menu
.favorite_body:
        move.w  d5,d1
        subi.w  #FAV_BODY_ROW,d1
        cmp.w   FAVORITE_ROWS(a6),d1
        bhs     .continue                      ; blank row before Devices
        move.w  SIDE_WIDTH(a6),d2
        subi.w  #SCROLL_PIXELS,d2
        cmp.w   d2,d0
        bhs     .favorite_scroll
        move.w  d1,d0
        add.w   FAVORITE_FIRST(a6),d0
        cmp.w   FAVORITE_COUNT(a6),d0
        bhs     .continue
        cmpi.b  #KEY_DO,d6
        beq.s   .favorite_menu
        bsr     favorite_at
        lea     FAVORITE_PATH(a0),a0
        bsr     navigation_open_favorite
        bra     .continue
.favorite_menu:
        move.w  d0,SIDEBAR_TARGET(a6)
        moveq   #POP_MENU_FAVORITE,d2
        bra.s   .sidebar_menu
.device_body:
        move.w  d5,d1
        sub.w   SIDE_DEV_ROW(a6),d1
        cmp.w   SIDE_ROWS(a6),d1
        bhs     .continue
        move.w  SIDE_WIDTH(a6),d2
        subi.w  #SCROLL_PIXELS,d2
        cmp.w   d2,d0
        bhs     .side_scroll
        move.w  d1,d0
        add.w   DEVICE_FIRST(a6),d0
        bsr     sidebar_device_at
        move.l  a0,d1
        beq     .continue
        cmpi.b  #KEY_DO,d6
        bne.s   .open_device
        move.w  d0,SIDEBAR_TARGET(a6)
        moveq   #POP_MENU_DEVICE,d2
.sidebar_menu:
        bsr     popup_position_menu
        bra     .continue
.open_device:
        bsr     app_select_device
        bra     .continue
.listing:
        cmpi.w  #HEADER_ROW,d5
        bne.s   .listing_body
        cmpi.b  #KEY_HIT,d6
        beq     .sort_header
        bra     .continue
.listing_body:
        move.w  d5,d1
        subq.w  #BODY_ROW,d1
        cmp.w   VISIBLE_ROWS(a6),d1
        bhs     .continue
        move.w  WIN_RECT+RECT_W(a6),d2
        subi.w  #SCROLL_PIXELS,d2
        cmp.w   d2,d0
        blo.s   .list_content
        cmpi.b  #KEY_HIT,d6
        beq     .list_scroll
        bra     .continue
.list_content:
        moveq   #0,d0
        move.w  d1,d0
        add.l   LIST_FIRST(a6),d0
        move.l  d0,d4
        addq.l  #1,d4
        bsr     directory_row_at
        cmpi.b  #KEY_DO,d6
        beq.s   .context
        move.l  a2,d0
        beq.s   .clear_selection
        move.w  d6,d3
        lsr.w   #8,d3
        andi.w  #3<<8,d6
        bne.s   .select
        cmp.l   d7,d4                          ; first stroke already selected this row
        beq.s   .activate_row
        ; On a BBQL, return to RPTR promptly so the next stroke is
        ; captured even with a full listing of dated entries.
        tst.b   QDOS_HOST(a6)
        beq.s   .select
        bsr     selection_paint_single
        bra.s   .arm
.select:
        bsr     selection_click
        tst.w   d6
        bne     .continue
.arm:
        move.l  d4,CLICK_ROW(a6)
        bra     .continue
.context:
        bsr     popup_menu
        bra     .continue
.clear_selection:
        bsr     selection_clear
        bra     .continue
.activate_row:
        bsr     file_activate
        bra     .continue
.favorite_scroll:
        moveq   #DRAG_FAVORITES,d3
        bra.s   .sidebar_scroll
.side_scroll:
        moveq   #DRAG_DEVICES,d3
.sidebar_scroll:
        cmpi.b  #KEY_DO,d6
        beq     .continue
        bra.s   .scroll_action
.list_scroll:
        moveq   #DRAG_LIST,d3
.scroll_action:
        move.w  d5,d0
        move.w  d3,-(sp)
        bsr     window_scroll_context
        bsr     window_scroll_hit
        move.w  (sp)+,d1
        bra.s   .apply_scroll
.drag:
        move.l  POINTER+PP_CHID(a6),d0
        cmp.l   WIN_CHANNEL(a6),d0
        bne.s   .drag_stop
        moveq   #0,d0
        move.w  POINTER+PP_Y(a6),d0
        divu    #CHAR_H,d0
        moveq   #0,d3
        move.b  SCROLL_DRAG(a6),d3
        move.w  d3,-(sp)
        bsr     window_scroll_context
        bsr     window_drag_delta
        move.w  (sp)+,d1
        tst.b   POINTER+PP_PRESSED(a6)
        bne.s   .apply_scroll
        clr.b   SCROLL_DRAG(a6)
.apply_scroll:
        cmpi.w  #DRAG_LIST,d1
        beq.s   .scroll_listing
        cmpi.w  #DRAG_FAVORITES,d1
        beq.s   .scroll_favorites
        bsr     window_scroll_devices
        bra     .continue
.scroll_favorites:
        bsr     sidebar_scroll_favorites
        bra     .continue
.drag_stop:
        clr.b   SCROLL_DRAG(a6)
        bra     .continue
.sort_header:
        move.w  WIN_RECT+RECT_W(a6),d1
        subi.w  #SCROLL_PIXELS,d1
        cmp.w   d1,d0
        bhs.s   .continue
        moveq   #SORT_NAME,d1
        cmp.w   SIZE_X(a6),d0
        blo.s   .sort
        moveq   #SORT_SIZE,d1
        cmp.w   DATE_X(a6),d0
        blo.s   .sort
        moveq   #SORT_DATE,d1
.sort:
        cmp.b   SORT_COLUMN(a6),d1
        bne.s   .new_column
        not.b   SORT_DESC(a6)
        bra.s   .sort_rows
.new_column:
        move.b  d1,SORT_COLUMN(a6)
        clr.b   SORT_DESC(a6)
.sort_rows:
        clr.l   SELECT_ANCHOR(a6)
        bsr     directory_sort
        clr.l   LIST_FIRST(a6)
        st      DRAW_PENDING(a6)
        bra     .continue
.page_up:
        moveq   #0,d0
        move.w  VISIBLE_ROWS(a6),d0
        neg.l   d0
        bra.s   .scroll_listing
.page_down:
        moveq   #0,d0
        move.w  VISIBLE_ROWS(a6),d0
        bra.s   .scroll_listing
.list_up:
        moveq   #-1,d0
        bra.s   .scroll_listing
.list_down:
        moveq   #1,d0
.scroll_listing:
        bsr.s   window_scroll_list
.continue:
        moveq   #0,d0
.done:
        movem.l (sp)+,d4-d7/a2
        rts
.close:
        moveq   #EVENT_CLOSE,d0
        bra.s   .done

;------------------------------------------------------------------------------
; window_scroll_list
; Input: D0.L signed row delta, A6 state. Output: clamps LIST_FIRST.
; Modifies D0-D1 and CCR. Repaints only when the viewport moves.
;------------------------------------------------------------------------------
window_scroll_list:
        add.l   LIST_FIRST(a6),d0
        bpl.s   .candidate
        moveq   #0,d0
.candidate:
        move.l  d0,-(sp)
        bsr     directory_count
        moveq   #0,d1
        move.w  VISIBLE_ROWS(a6),d1
        sub.l   d1,d0
        bpl.s   .limit
        moveq   #0,d0
.limit:
        move.l  (sp)+,d1
        cmp.l   d0,d1
        bls.s   .select
        move.l  d0,d1
.select:
        cmp.l   LIST_FIRST(a6),d1
        beq.s   .done
        move.l  d1,LIST_FIRST(a6)
        st      DRAW_PENDING(a6)
.done:
        rts

;------------------------------------------------------------------------------
; window_scroll_devices / window_scroll_sidebar
; Input: D0.L signed row delta, A6 state. Shared entry also takes A0 first
; row word, D1.W total, D2.W visible. Output: clamps the sidebar viewport.
; Modifies D0-D2, A0 and CCR. Repaints only when the viewport moves.
;------------------------------------------------------------------------------
window_scroll_devices:
        lea     DEVICE_FIRST(a6),a0
        move.w  SIDE_DEV_COUNT(a6),d1
        move.w  SIDE_ROWS(a6),d2
window_scroll_sidebar:
        sub.w   d2,d1
        bcc.s   .limit
        moveq   #0,d1
.limit:
        andi.l  #$ffff,d1
        moveq   #0,d2
        move.w  (a0),d2
        add.l   d2,d0
        bpl.s   .candidate
        moveq   #0,d0
.candidate:
        cmp.l   d1,d0
        bls.s   .select
        move.w  d1,d0
.select:
        cmp.w   (a0),d0
        beq.s   .done
        move.w  d0,(a0)
        st      DRAW_PENDING(a6)
.done:
        rts

;------------------------------------------------------------------------------
; window_redraw / window_draw
; Input: A6 state. Redraw services a pending request in the main or collision
; loop. Draw forces a full repaint from the cached directory and devices.
; Output: D0.L first drawing status. ERR_NC schedules a retry. Modifies
; D0-D3, A0-A1 and CCR. A pending full repaint always takes priority, e.g.
; when displaying a report after reloading a directory.
;------------------------------------------------------------------------------
window_redraw:
        tst.b   DRAW_PENDING(a6)
        bmi.s   window_draw
        btst    #DRAW_OPEN_BIT,DRAW_PENDING(a6)
        bne     popup_present
        btst    #DRAW_DEVICES_BIT,DRAW_PENDING(a6)
        bne     window_redraw_devices
        bra     popup_redraw_edit

window_draw:
        movem.l d4-d7/a2-a4,-(sp)
        bsr     popup_discard                  ; never restore a pre-repaint image
        clr.l   DRAW_ERROR(a6)
        clr.b   DRAW_PENDING(a6)
        moveq   #INK_BLACK,d1
        moveq   #IOW_SPAP,d0
        bsr     window_io
        moveq   #IOW_CLR,d0
        bsr     window_io
        moveq   #INK_GREEN,d1
        moveq   #0,d4
        moveq   #1,d5
        bsr     window_fill_rows
        moveq   #INK_WHITE,d1
        move.w  WIN_ROWS(a6),d4
        subq.w  #1,d4
        bsr     window_fill_rows
        bsr     window_divider

        ; The title supplies the top edge. Keep the other edges inside the
        ; console so PE hit testing and saved window dimensions stay fixed.
        moveq   #1,d4
        move.w  WIN_ROWS(a6),d5
        subq.w  #1,d5
        moveq   #INK_GREEN,d1
        moveq   #0,d2
        moveq   #BORDER_PIXELS,d3
        bsr     window_fill_region
        moveq   #INK_GREEN,d1
        move.w  WIN_RECT+RECT_W(a6),d2
        subq.w  #BORDER_PIXELS,d2
        moveq   #BORDER_PIXELS,d3
        bsr     window_fill_region

        moveq   #INK_GREEN,d1
        moveq   #IOW_SSTR,d0
        bsr     window_io
        moveq   #INK_BLACK,d1
        bsr     window_ink
        lea     title_text(pc),a1
        moveq   #1,d1
        moveq   #0,d2
        bsr     window_text
        lea     close_text(pc),a1
        move.w  WIN_COLS(a6),d1
        subi.w  #CLOSE_WIDTH+2,d1
        moveq   #0,d2
        bsr     window_text
        lea     edit_path_button(pc),a1
        move.w  WIN_COLS(a6),d1
        subi.w  #CLOSE_WIDTH+10,d1
        moveq   #0,d2
        bsr     window_text
        lea     apps_button(pc),a1
        move.w  WIN_COLS(a6),d1
        subi.w  #CLOSE_WIDTH+18,d1
        moveq   #0,d2
        bsr     window_text

        bsr     window_draw_navigation
        moveq   #INK_GREEN,d1
        bsr     window_ink
        lea     favorites_text(pc),a1
        moveq   #1,d1
        moveq   #HEADER_ROW,d2
        bsr     window_text
        lea     devices_text(pc),a1
        moveq   #1,d1
        move.w  SIDE_DEV_ROW(a6),d2
        subq.w  #1,d2
        bsr     window_text
        lea     refresh_text(pc),a1
        moveq   #REFRESH_COL,d1
        move.w  SIDE_DEV_ROW(a6),d2
        subq.w  #1,d2
        bsr     window_text

        lea     name_text(pc),a1
        move.w  NAME_COL(a6),d1
        moveq   #SORT_NAME,d4
        bsr     window_header
        lea     size_text(pc),a1
        move.w  SIZE_COL(a6),d1
        subq.w  #SIZE_HEADER_CELLS,d1
        moveq   #SORT_SIZE,d4
        bsr     window_header
        lea     date_text(pc),a1
        move.w  DATE_COL(a6),d1
        moveq   #SORT_DATE,d4
        bsr     window_header

        bsr     window_draw_favorites
        bsr     window_draw_devices
        bsr     window_draw_listing
        bsr     window_draw_scroll
        bsr     window_draw_status
        lea     resize_text(pc),a1
        move.w  WIN_COLS(a6),d1
        subq.w  #4,d1
        move.w  WIN_ROWS(a6),d2
        subq.w  #1,d2
        bsr     window_text
        bsr     window_bottom_edge
        tst.l   DRAW_ERROR(a6)
        bne.s   .status
        tst.b   POPUP_KIND(a6)
        beq.s   .status
        movem.l (sp)+,d4-d7/a2-a4
        bra     popup_present
.status:
        move.l  DRAW_ERROR(a6),d0
        cmpi.l  #ERR_NC,d0
        bne.s   .done
        st      DRAW_PENDING(a6)
.done:
        movem.l (sp)+,d4-d7/a2-a4
        rts

;------------------------------------------------------------------------------
; window_header
; Input: A1 counted label, D1.W column, D4.B sort key, A6 state.
; Output: heading with its direction mark if active. Modifies D0-D3,
; A0-A1 and CCR.
;------------------------------------------------------------------------------
window_header:
        move.w  d1,d0
        add.w   (a1),d0
        addq.w  #1,d0
        move.w  d0,-(sp)
        moveq   #HEADER_ROW,d2
        bsr     window_text
        move.w  (sp)+,d1
        cmp.b   SORT_COLUMN(a6),d4
        bne.s   .done
        lea     arrow_up(pc),a1
        tst.b   SORT_DESC(a6)
        beq.s   .write
        lea     arrow_down(pc),a1
.write:
        moveq   #HEADER_ROW,d2
        bra     window_text
.done:
        rts

;------------------------------------------------------------------------------
; window_draw_devices
; Input: A6 state and a cleared window. Output: visible device rows.
; Modifies D0-D7, A0-A3 and CCR.
;------------------------------------------------------------------------------
window_draw_devices:
        move.w  SIDE_DEV_ROW(a6),d4
        move.w  DEVICE_FIRST(a6),d6
.next:
        tst.l   DRAW_ERROR(a6)
        bne     .done
        move.w  d4,d0
        sub.w   SIDE_DEV_ROW(a6),d0
        cmp.w   SIDE_ROWS(a6),d0
        bhs.s   .done
        cmp.w   SIDE_DEV_COUNT(a6),d6
        bhs     .done
        move.w  d6,d0
        bsr     sidebar_device_at
        movea.l a0,a2
        lea     DEVICE_SELECTED(a6),a1
        bsr     counted_name_equal
        bsr.s   window_sidebar_ink
        movea.l a2,a1
        moveq   #1,d1
        move.w  d4,d2
        bsr     window_text
        tst.b   SHOW_HIDDEN(a6)
        beq.s   .advance
        movea.l a2,a0
        bsr     sidebar_hidden
        move.l  a0,d0
        beq.s   .advance
        lea     hidden_device_marker(pc),a1
        moveq   #8,d1
        move.w  d4,d2
        bsr     window_text
.advance:
        addq.w  #1,d4
        addq.w  #1,d6
        bra     .next
.done:
        moveq   #INK_BLACK,d1
        moveq   #IOW_SSTR,d0
        bra     window_io

;------------------------------------------------------------------------------
; window_sidebar_ink
; Input: D0.L zero for the current location, D4.W row, A6 state. Output:
; draws its highlight and sets text colours for the caller. Modifies
; D0-D3, A0-A1 and CCR, preserving the viewport counters in D4-D7.
;------------------------------------------------------------------------------
window_sidebar_ink:
        moveq   #INK_BLACK,d1
        tst.l   d0
        bne.s   .normal
        move.l  d5,-(sp)
        moveq   #INK_GREEN,d1
        moveq   #0,d2
        move.w  SIDE_WIDTH(a6),d3
        subi.w  #SCROLL_PIXELS,d3
        moveq   #1,d5
        bsr     window_fill_region
        move.l  (sp)+,d5
        moveq   #INK_GREEN,d1
        moveq   #IOW_SSTR,d0
        bsr     window_io
        moveq   #INK_BLACK,d1
        bra     window_ink
.normal:
        moveq   #IOW_SSTR,d0
        bsr     window_io
        moveq   #INK_WHITE,d1
        bra     window_ink

;------------------------------------------------------------------------------
; window_draw_listing / window_clear_highlights
; Input: A6 state. Draw Listing paints all visible rows on a cleared window.
; Clear Highlights removes only visible picks before replacing the selection.
; The caller resets the selection count, anchor and offscreen picks.
; Modifies D0-D7, A0-A3, DRAW_ERROR, TEXT_BUFFER and CCR. No file I/O.
;------------------------------------------------------------------------------
window_draw_listing:
        moveq   #0,d0
        bra.s   window_paint_rows
window_clear_highlights:
        moveq   #1,d0

; Shared loop with the same contract. Save the highlights-only flag across
; row formatting, which uses all eight data registers.
window_paint_rows:
        move.w  d0,-(sp)
        moveq   #BODY_ROW,d4
        move.l  LIST_FIRST(a6),d5
.entry:
        tst.l   DRAW_ERROR(a6)
        bne.s   .done
        move.w  d4,d0
        subq.w  #BODY_ROW,d0
        cmp.w   VISIBLE_ROWS(a6),d0
        bhs.s   .done
        move.l  d5,d0
        bsr     directory_row_at
        move.l  a2,d0
        beq.s   .done
        tst.w   (sp)
        beq.s   .paint
        tst.l   ROW_PICK(a2)
        ble.s   .advance
        clr.l   ROW_PICK(a2)
        btst    #0,d5
        bne.s   .paint                         ; striped rows fill their own background
        moveq   #INK_BLACK,d1
        bsr     window_entry_fill
.paint:
        bsr.s   window_draw_entry
.advance:
        addq.w  #1,d4
        addq.l  #1,d5
        bra.s   .entry
.done:
        addq.l  #2,sp
        rts

;------------------------------------------------------------------------------
; window_draw_entry
; Input: A2 row, D4.W screen row, D5.L listing index, A6 state.
; Output: one directory/file line.
; Modifies D0-D3, D6-D7, A0-A1 and CCR.
;------------------------------------------------------------------------------
window_draw_entry:
        tst.l   ROW_PICK(a2)
        ble.s   .unselected
        moveq   #INK_GREEN,d1
        bsr     window_entry_fill
        moveq   #INK_GREEN,d1
        bra.s   .strip
.unselected:
        btst    #0,d5
        beq.s   .plain
        move.w  SIDE_WIDTH(a6),d2
        addq.w  #DIVIDER_WIDTH,d2
        move.w  WIN_RECT+RECT_W(a6),d3
        sub.w   d2,d3
        subi.w  #SCROLL_PIXELS,d3
        bsr     window_stripe
        bra.s   .entry_ink
.plain:
        moveq   #INK_BLACK,d1
.strip:
        moveq   #IOW_SSTR,d0
        bsr     window_io
.entry_ink:
        move.w  NAME_COL(a6),d7
        moveq   #INK_WHITE,d1
        cmpi.b  #TYPE_DIR,ROW_TYPE(a2)
        bne.s   .name
        moveq   #INK_GREEN,d1
        bsr     window_entry_ink
        lea     dir_text(pc),a1
        move.w  d7,d1
        move.w  d4,d2
        bsr     window_text
        addq.w  #DIR_MARK_WIDTH,d7
        moveq   #INK_GREEN,d1
.name:
        bsr     window_entry_ink
        lea     ROW_NAME(a2),a0
        lea     TEXT_BUFFER(a6),a1
        moveq   #0,d0
        move.b  ROW_NAME_LEN(a2),d0
        move.w  NAME_LIMIT(a6),d1
        sub.w   d7,d1
        bsr     format_name
        move.w  d0,d3
        lea     TEXT_BUFFER(a6),a1
        move.w  d7,d1
        move.w  d4,d2
        bsr     window_write
        moveq   #INK_WHITE,d1
        bsr     window_entry_ink

        cmpi.b  #TYPE_DIR,ROW_TYPE(a2)
        beq.s   .date
        move.l  ROW_BYTES(a2),d0
        lea     TEXT_BUFFER(a6),a1
        cmpi.l  #SIZE_UNKNOWN,d0
        beq.s   .unknown_size
        bsr     format_size
        lea     TEXT_BUFFER(a6),a0
        suba.l  a0,a1
        move.w  a1,d3
        movea.l a0,a1
        bra.s   .size
.unknown_size:
        move.b  #'?',(a1)
        moveq   #1,d3
.size:
        move.w  SIZE_COL(a6),d1
        sub.w   d3,d1
        move.w  d4,d2
        bsr     window_write
.date:
        move.l  ROW_DATE(a2),d0
        lea     TEXT_BUFFER(a6),a1
        tst.l   d0
        beq.s   .missing_date
        cmpi.w  #TIMESTAMP_MIN_W,WIN_RECT+RECT_W(a6)
        blo.s   .date_only
        bsr     format_timestamp
        moveq   #TIMESTAMP_WIDTH,d3
        bra.s   .date_buffer
.date_only:
        bsr     format_date
        moveq   #DATE_WIDTH,d3
.date_buffer:
        lea     TEXT_BUFFER(a6),a1
        bra.s   .write_date
.missing_date:
        move.b  #'-',(a1)
        moveq   #1,d3
.write_date:
        move.w  DATE_COL(a6),d1
        move.w  d4,d2
        bra     window_write

;------------------------------------------------------------------------------
; window_entry_fill / window_entry_ink
; Input: D1 colour, A2 row, D4.W screen row, A6 state. Output: listing-only
; fill or contrasting ink for a selected row. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
window_entry_fill:
        move.w  SIDE_WIDTH(a6),d2
        addq.w  #DIVIDER_WIDTH,d2
        move.w  WIN_RECT+RECT_W(a6),d3
        sub.w   d2,d3
        subi.w  #SCROLL_PIXELS,d3
        move.l  d5,-(sp)
        moveq   #1,d5
        bsr     window_fill_region
        move.l  (sp)+,d5
        rts

window_entry_ink:
        tst.l   ROW_PICK(a2)
        ble.s   .normal
        moveq   #INK_BLACK,d1
.normal:
        bra     window_ink

;------------------------------------------------------------------------------
; window_draw_scroll
; Input: A6 state. Output: independent scrollbars for overflowing panes.
; Modifies D0-D7, A0-A2 and CCR.
;------------------------------------------------------------------------------
window_draw_scroll:
        moveq   #INK_BLACK,d1
        moveq   #IOW_SSTR,d0
        bsr     window_io
        moveq   #INK_WHITE,d1
        bsr     window_ink
        moveq   #DRAG_FAVORITES,d3
        bsr.s   window_draw_side_scroll
        moveq   #DRAG_DEVICES,d3
        bsr.s   window_draw_side_scroll
        bsr     directory_count
        move.l  d0,d7
        moveq   #BODY_ROW,d4
        moveq   #0,d5
        move.w  VISIBLE_ROWS(a6),d5
        move.l  LIST_FIRST(a6),d6
        move.w  WIN_RECT+RECT_W(a6),d0
        subi.w  #SCROLL_PIXELS,d0
        movea.w d0,a2
        bra.s   window_draw_scrollbar

;------------------------------------------------------------------------------
; window_draw_side_scroll
; Input: D3.B DRAG_DEVICES or DRAG_FAVORITES, A6 state, white on black.
; Output: draws the requested sidebar scrollbar if the pane overflows.
; Modifies D0-D7, A0-A2 and CCR.
;------------------------------------------------------------------------------
window_draw_side_scroll:
        bsr     window_scroll_context
        move.w  SIDE_WIDTH(a6),d0
        subi.w  #SCROLL_PIXELS,d0
        movea.w d0,a2

;------------------------------------------------------------------------------
; window_draw_scrollbar
; Input: D4.W top row, D5.L visible rows, D6.L first visible entry,
; D7.L total entries, A2 left pixel, A6 state. Output: arrows and thumb
; when needed. Modifies D0-D7, A0-A1 and CCR.
;------------------------------------------------------------------------------
window_draw_scrollbar:
        cmp.l   d5,d7
        bls.s   .done
        cmpi.w  #2,d5
        bls.s   .only_arrows
        bsr     window_scroll_metrics
        move.w  d0,-(sp)
        sub.w   d0,d1
        move.w  d1,-(sp)
        move.w  d5,d7
        move.w  d4,d6
        addq.w  #1,d4
        subq.w  #2,d5
        moveq   #SCROLL_PAPER,d1
        move.w  a2,d2
        addq.w  #2,d2
        moveq   #SCROLL_THUMB_W,d3
        bsr     window_fill_region
        move.w  (sp)+,d5
        move.w  (sp)+,d4
        moveq   #INK_GREEN,d1
        move.w  a2,d2
        addq.w  #2,d2
        moveq   #SCROLL_THUMB_W,d3
        bsr     window_fill_region
        bra.s   .arrows
.only_arrows:
        move.w  d5,d7
        move.w  d4,d6
.arrows:
        moveq   #0,d0
        move.w  a2,d0
        addq.w  #5,d0
        divu    #CHAR_W,d0
        move.w  d0,d4
        move.w  d4,d1
        move.w  d6,d2
        lea     arrow_up(pc),a1
        bsr     window_text
        move.w  d4,d1
        move.w  d6,d2
        add.w   d7,d2
        subq.w  #1,d2
        lea     arrow_down(pc),a1
        bra     window_text
.done:
        rts

;------------------------------------------------------------------------------
; window_scroll_metrics
; Input: D4.W top row, D5.L visible, D6.L first entry, D7.L total > visible.
; Output: D0.W thumb start, D1.W exclusive end, both in window rows.
; Modifies D0-D3 and CCR. Normalize large counts for the 68000 word divide.
;------------------------------------------------------------------------------
window_scroll_metrics:
        move.w  d5,d3
        subq.w  #2,d3
        moveq   #0,d2
        move.w  d7,d2
        cmpi.l  #$ffff,d7
        bls.s   .length
        move.w  #$ffff,d2                       ; forces a one-row thumb
.length:
        move.w  d5,d0
        mulu    d3,d0
        divu    d2,d0
        tst.w   d0
        bne.s   .thumb
        moveq   #1,d0
.thumb:
        move.w  d0,-(sp)
        sub.w   d0,d3
        move.l  d7,d1
        sub.l   d5,d1
        move.l  d6,d2
        cmpi.l  #$ffff,d1
        bls.s   .position
        lsr.l   #1,d1
        lsr.l   #1,d2
.position:
        move.w  d2,d0
        mulu    d3,d0
        divu    d1,d0
        add.w   d4,d0
        addq.w  #1,d0
        move.w  (sp)+,d1
        add.w   d0,d1
        rts

;------------------------------------------------------------------------------
; window_scroll_context
; Input: D3.B DRAG_* pane, A6 state. Output: D4.W top row, D5.L visible,
; D6.L first entry, D7.L total. Preserves D0 and D3. Modifies D1 and CCR.
;------------------------------------------------------------------------------
window_scroll_context:
        cmpi.b  #DRAG_LIST,d3
        beq.s   .list
        moveq   #0,d5
        moveq   #0,d6
        moveq   #0,d7
        cmpi.b  #DRAG_FAVORITES,d3
        beq.s   .favorites
        move.w  SIDE_DEV_ROW(a6),d4
        move.w  SIDE_ROWS(a6),d5
        move.w  DEVICE_FIRST(a6),d6
        move.w  SIDE_DEV_COUNT(a6),d7
        rts
.favorites:
        moveq   #FAV_BODY_ROW,d4
        move.w  FAVORITE_ROWS(a6),d5
        move.w  FAVORITE_FIRST(a6),d6
        move.w  FAVORITE_COUNT(a6),d7
        rts
.list:
        move.l  d0,-(sp)
        bsr     directory_count
        move.l  d0,d7
        move.l  (sp)+,d0
        moveq   #BODY_ROW,d4
        moveq   #0,d5
        move.w  VISIBLE_ROWS(a6),d5
        move.l  LIST_FIRST(a6),d6
        rts

;------------------------------------------------------------------------------
; window_scroll_hit
; Input: D0.W clicked row, D3.B pane, D4.W top row, D5.L visible,
; D6.L first entry, D7.L total, A6 state. Output: D0.L signed line/page
; delta, or starts a thumb drag. Modifies D0-D3 and CCR.
;------------------------------------------------------------------------------
window_scroll_hit:
        cmp.l   d5,d7
        bls.s   .no_delta
        cmp.w   d4,d0
        beq.s   .up
        move.w  d4,d1
        add.w   d5,d1
        subq.w  #1,d1
        cmp.w   d1,d0
        beq.s   .down
        move.w  d3,-(sp)
        move.w  d0,-(sp)
        bsr     window_scroll_metrics
        move.w  (sp)+,d2
        move.w  (sp)+,d3
        cmp.w   d0,d2
        blo.s   .page_up
        cmp.w   d1,d2
        blo.s   .thumb
        move.l  d5,d0
        rts
.thumb:
        tst.b   POINTER+PP_PRESSED(a6)
        beq.s   .no_delta
        move.b  d3,SCROLL_DRAG(a6)
        sub.w   d0,d2
        move.b  d2,DRAG_GRIP(a6)
        bra.s   .no_delta
.page_up:
        move.l  d5,d0
        neg.l   d0
        rts
.up:
        moveq   #-1,d0
        rts
.down:
        moveq   #1,d0
        rts
.no_delta:
        moveq   #0,d0
        rts

;------------------------------------------------------------------------------
; window_drag_delta
; Input: same pane metrics as window_scroll_hit with D0.W pointer row.
; Output: D0.L signed offset for the thumb position. Modifies D0-D3 and CCR.
; Leaves the viewport at the start/end when the thumb reaches either stop.
;------------------------------------------------------------------------------
window_drag_delta:
        move.w  d0,-(sp)
        bsr     window_scroll_metrics
        sub.w   d0,d1                           ; thumb height
        moveq   #0,d3
        move.w  d5,d3
        subq.w  #2,d3
        sub.w   d1,d3                           ; permitted thumb travel
        moveq   #0,d2
        move.w  (sp)+,d2
        sub.w   d4,d2
        subq.w  #1,d2
        moveq   #0,d0
        move.b  DRAG_GRIP(a6),d0
        sub.w   d0,d2
        ble.s   .start
        move.l  d7,d0
        sub.l   d5,d0
        cmp.w   d3,d2
        bhs.s   .delta
        cmpi.l  #$ffff,d0
        bhi.s   .large
        mulu    d2,d0
        divu    d3,d0
        andi.l  #$ffff,d0
        bra.s   .delta
.large:
        lsr.l   #1,d0
        mulu    d2,d0
        divu    d3,d0
        andi.l  #$ffff,d0
        add.l   d0,d0
        bra.s   .delta
.start:
        moveq   #0,d0
.delta:
        sub.l   d6,d0
        rts

;------------------------------------------------------------------------------
; window_redraw_devices
; Input: A6 state after discovery. Output: D0.L first paint status. Erase
; the previous device rows and scrollbar, including any rows now unused.
; Leave the request pending if PE locks the console during this paint.
; Modifies D0-D3, A0-A1, CCR, TEXT_BUFFER, DRAW_ERROR and DRAW_PENDING.
;------------------------------------------------------------------------------
window_redraw_devices:
        movem.l d4-d7/a2-a3,-(sp)
        clr.l   DRAW_ERROR(a6)
        moveq   #INK_BLACK,d1
        moveq   #BORDER_PIXELS,d2              ; preserve the left edge on refresh
        move.w  SIDE_WIDTH(a6),d3
        sub.w   d2,d3
        move.w  SIDE_DEV_ROW(a6),d4
        move.w  SIDE_ROWS(a6),d5
        bsr     window_fill_region
        bsr     window_draw_devices
        moveq   #INK_WHITE,d1
        bsr     window_ink
        moveq   #DRAG_DEVICES,d3
        bsr     window_draw_side_scroll
        bsr     window_paint_status
        move.l  DRAW_ERROR(a6),d0
        bne.s   .done
        clr.b   DRAW_PENDING(a6)
.done:
        movem.l (sp)+,d4-d7/a2-a3
        rts

;------------------------------------------------------------------------------
; window_listing_counts
; Input: A1 at TEXT_BUFFER, A6 state. Output: A1 after the idle footer.
; Modifies D0-D3, D6-D7, A0-A1, TEXT_BUFFER and CCR. Keep both sector
; counts intact even at the minimum width of 48 usable characters.
;------------------------------------------------------------------------------
window_listing_counts:
        moveq   #0,d0
        move.w  CURRENT_LIST+LIST_DIRS+VEC_COUNT(a6),d0
        move.w  d0,d6
        bsr     format_uint
        lea     dir_count_text(pc),a0
        cmpi.w  #1,d6
        bne.s   .write_folder_count
        lea     dir_count_single(pc),a0
.write_folder_count:
        move.w  (a0)+,d0
        bsr     bytes_copy
        moveq   #0,d0
        move.w  CURRENT_LIST+LIST_FILES+VEC_COUNT(a6),d0
        move.w  d0,d6
        bsr     format_uint
        lea     file_count_text(pc),a0
        cmpi.w  #1,d6
        bne.s   .write_file_count
        lea     file_count_single(pc),a0
.write_file_count:
        move.w  (a0)+,d0
        bsr     bytes_copy
        tst.l   SECTORS_TOTAL(a6)
        beq.s   .done
        move.l  a1,d7                          ; keep the suffix for narrow windows
        move.b  #',',(a1)+
        move.b  #' ',(a1)+
        bsr     format_space
        lea     TEXT_BUFFER(a6),a0
        move.l  a1,d0
        sub.l   a0,d0
        addq.w  #STATUS_MARGIN,d0
        cmp.w   WIN_COLS(a6),d0
        bls.s   .done
        move.l  a1,d6
        sub.l   d7,d6
        movea.l a0,a1
        moveq   #0,d0
        move.w  CURRENT_LIST+LIST_DIRS+VEC_COUNT(a6),d0
        bsr     format_uint
        move.b  #'D',(a1)+
        move.b  #' ',(a1)+
        moveq   #0,d0
        move.w  CURRENT_LIST+LIST_FILES+VEC_COUNT(a6),d0
        bsr     format_uint
        move.b  #'F',(a1)+
        movea.l d7,a0
        move.w  d6,d0
        bra     bytes_copy
.done:
        rts

;------------------------------------------------------------------------------
; window_progress / window_paint_status
; Input: A6 state. Output: repaint the footer, leaving the resize grip.
; Progress starts a paint before synchronous I/O. Paint Status continues
; the current paint and preserves its first error. Modifies D0-D3, A0-A1,
; CCR, TEXT_BUFFER and DRAW_ERROR. Paint Status also modifies D4-D7.
;------------------------------------------------------------------------------
window_progress:
        movem.l d4-d7,-(sp)
        clr.l   DRAW_ERROR(a6)
        bsr.s   window_paint_status
        movem.l (sp)+,d4-d7
        rts
window_paint_status:
        move.w  WIN_ROWS(a6),d4
        subq.w  #1,d4
        moveq   #1,d5
        moveq   #BORDER_PIXELS,d2
        move.w  WIN_COLS(a6),d3
        subq.w  #5,d3
        mulu    #CHAR_W,d3
        sub.w   d2,d3
        moveq   #INK_WHITE,d1
        bsr     window_fill_region
        bsr.s   window_draw_status

; A6 console state. Restores the bottom edge after the last footer write.
; Modifies D0-D3, A0-A1, TEXT_BUFFER and CCR.
window_bottom_edge:
        lea     TEXT_BUFFER(a6),a1
        move.w  WIN_RECT+RECT_W(a6),RECT_W(a1)
        move.w  #BORDER_PIXELS,RECT_H(a1)
        clr.w   RECT_X(a1)
        move.w  WIN_RECT+RECT_H(a6),d0
        subq.w  #BORDER_PIXELS,d0
        move.w  d0,RECT_Y(a1)
        moveq   #INK_GREEN,d1
        moveq   #IOW_BLOK,d0
        bra     window_io

;------------------------------------------------------------------------------
; window_draw_status
; Input: A6 state. Output: status message, full selected name or counts.
; Modifies D0-D3, D6-D7, A0-A1, TEXT_BUFFER and CCR.
;------------------------------------------------------------------------------
window_draw_status:
        moveq   #INK_WHITE,d1
        moveq   #IOW_SSTR,d0
        bsr     window_io
        moveq   #INK_BLACK,d1
        bsr     window_ink
        lea     TEXT_BUFFER(a6),a1
        cmpi.b  #STATUS_CHECK,STATUS_KIND(a6)
        beq     .checking
        cmpi.b  #STATUS_TRANSFER,STATUS_KIND(a6)
        beq     .transfer
        cmpi.b  #STATUS_PREF_ERR,STATUS_KIND(a6)
        beq     .error
        cmpi.b  #STATUS_LOADING,STATUS_KIND(a6)
        beq     .loading
        cmpi.b  #STATUS_ERROR,STATUS_KIND(a6)
        beq     .error
        cmpi.b  #STATUS_SCAN_ERR,STATUS_KIND(a6)
        beq     .error
        tst.l   SCAN_DRIVERS+VEC_DATA(a6)
        beq.s   .idle
        lea     scanning_text(pc),a1
        bra     .write_counted
.idle:
        tst.w   CURRENT_PATH(a6)
        bne.s   .listing_status
        lea     initial_text(pc),a1
        tst.w   DEVICES+VEC_COUNT(a6)
        bne     .write_counted
        lea     no_devices_text(pc),a1
        bra     .write_counted
.listing_status:
        cmpi.l  #1,SELECT_COUNT(a6)
        bne.s   .counts
        lea     SELECT_NAME(a6),a1
        bra     .write_counted
.counts:
        bsr     window_listing_counts
        bra.s   .write_buffer
.checking:
        lea     checking_text(pc),a0
        move.w  (a0)+,d0
        bsr     bytes_copy
        lea     PROBE_PATH(a6),a0
        bra.s   .append_path
.loading:
        lea     reading_text(pc),a0
        bra.s   .target_path
.error:
        move.l  STATUS_CODE(a6),d0
        bsr     format_error_reason
        move.l  a0,d1
        beq.s   .numeric_error
        cmpi.b  #STATUS_PREF_ERR,STATUS_KIND(a6)
        bne.s   .write_reason
        move.l  a0,-(sp)
        lea     settings_reason_text(pc),a0
        move.w  (a0)+,d0
        bsr     bytes_copy
        movea.l (sp)+,a0
.write_reason:
        move.w  (a0)+,d0
        bsr     bytes_copy
        lea     reason_path_gap(pc),a0
        bra.s   .error_target
.numeric_error:
        lea     error_text(pc),a0
        cmpi.b  #STATUS_PREF_ERR,STATUS_KIND(a6)
        bne.s   .write_number
        lea     settings_error_text(pc),a0
.write_number:
        bsr     format_error_number
        lea     error_at_text(pc),a0
.error_target:
        cmpi.b  #STATUS_ERROR,STATUS_KIND(a6)
        bne.s   .write_buffer
.target_path:
        move.w  (a0)+,d0
        bsr     bytes_copy
        lea     NEXT_PATH(a6),a0
.append_path:
        move.w  (a0)+,d0
        bsr     bytes_copy
.write_buffer:
        lea     TEXT_BUFFER(a6),a0
        suba.l  a0,a1
        move.w  a1,d3
        move.w  WIN_COLS(a6),d0
        subq.w  #STATUS_MARGIN,d0
        cmp.w   d0,d3
        bls.s   .status_width
        move.w  d0,d3
.status_width:
        movea.l a0,a1
        moveq   #1,d1
        move.w  WIN_ROWS(a6),d2
        subq.w  #1,d2
        bra.s   window_write
.transfer:
        bsr     transfer_status_text
        bra.s   .write_buffer
.write_counted:
        moveq   #1,d1
        move.w  WIN_ROWS(a6),d2
        subq.w  #1,d2
        bra.s   window_text

;------------------------------------------------------------------------------
; window_ink
; Input: D1.B QL ink colour, A6 state. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
window_ink:
        moveq   #IOW_SINK,d0
        bra     window_io

;------------------------------------------------------------------------------
; window_text / window_write
; Input: D1.W column, D2.W row, A1 counted string or raw text with D3.W
; length. Output: writes clipped text. Modifies D0-D3, A0-A1 and CCR.
; Keep the last column clear so a full bottom row cannot scroll the console.
;------------------------------------------------------------------------------
window_text:
        move.w  (a1)+,d3
window_write:
        move.w  WIN_COLS(a6),d0
        subq.w  #1,d0
        sub.w   d1,d0
        bhi.s   .clip
        rts
.clip:
        cmp.w   d0,d3
        bls.s   .position
        move.w  d0,d3
.position:
        moveq   #IOW_SPOS,d0

;------------------------------------------------------------------------------
; window_write_at
; Input: D0.B position trap, D1/D2 column and row or X/Y in pixels,
; D3.W length, A1 bytes, A6 console. Output: bounded text at the requested
; origin. Caller fits the text within the window. Modifies D0-D3, A0-A1,
; DRAW_ERROR and CCR.
;------------------------------------------------------------------------------
window_write_at:
        tst.w   d3
        beq.s   .done
        movem.l d3/a1,-(sp)
        bsr.s   window_io
        movem.l (sp)+,d3/a1
        move.w  d3,d2
        moveq   #0,d1
        moveq   #IOB_SMUL,d0
        bra.s   window_io
.done:
        rts

;------------------------------------------------------------------------------
; window_fill_rows / window_fill_region / window_region
; Input: A6 state, D1 colour, D4.W start row and D5.W row count.
; For region, D2.W left and D3.W width in pixels. window_region also
; takes D0 as the block trap key. Output: fills a block. Modifies D0-D3,
; A0-A1 and CCR.
;------------------------------------------------------------------------------
window_fill_rows:
        moveq   #0,d2
        move.w  WIN_RECT+RECT_W(a6),d3
window_fill_region:
        moveq   #IOW_BLOK,d0
window_region:
        lea     TEXT_BUFFER(a6),a1
        move.w  d3,RECT_W(a1)
        move.w  d2,RECT_X(a1)
        move.w  d5,d2
        mulu    #CHAR_H,d2
        move.w  d2,RECT_H(a1)
        move.w  d4,d2
        mulu    #CHAR_H,d2
        move.w  d2,RECT_Y(a1)
        bra.s   window_io

;------------------------------------------------------------------------------
; window_divider
; Input: A6 state. Output: draws the vertical divider above the status bar.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
window_divider:
        lea     TEXT_BUFFER(a6),a1
        move.w  SIDE_WIDTH(a6),d1
        bsr.s   window_divider_rect
        moveq   #INK_GREEN,d1
        moveq   #IOW_BLOK,d0
        bra.s   window_io

;------------------------------------------------------------------------------
; window_divider_rect
; Input: D1.W sidebar width, A1 rectangle storage, A6 state. Output: fill
; the window-relative strip between header and footer. Modifies D0 and CCR.
;------------------------------------------------------------------------------
window_divider_rect:
        move.w  #DIVIDER_WIDTH,RECT_W(a1)
        move.w  WIN_RECT+RECT_H(a6),d0
        subi.w  #(HEADER_ROW+FOOTER_ROWS)*CHAR_H,d0
        move.w  d0,RECT_H(a1)
        move.w  d1,RECT_X(a1)
        move.w  #HEADER_ROW*CHAR_H,RECT_Y(a1)
        rts

;------------------------------------------------------------------------------
; window_io
; Input: D0 trap key, D1-D2/A1 per trap, A6 state. Output: D0.L status.
; Modifies D0-D3, A0-A1 and CCR. Latch the first error, including a busy
; window, and skip the rest of that repaint. No screen call blocks.
;------------------------------------------------------------------------------
window_io:
        tst.l   DRAW_ERROR(a6)
        beq.s   .trap
        move.l  DRAW_ERROR(a6),d0
        rts
.trap:
        movea.l WIN_CHANNEL(a6),a0
        moveq   #0,d3
        trap    #3
        move.l  d0,DRAW_ERROR(a6)
        rts

;------------------------------------------------------------------------------
; window_stripe
; Input: D2.W left and D3.W width in pixels, D4.W row, A6 state.
; Output: dim background and matching text strip for a listing row or
; input field. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
window_stripe:
        movem.l d5/a2,-(sp)
        movem.l d2-d3,-(sp)
        tst.b   QDOS_HOST(a6)
        bne.s   .ql_colour
        move.l  #ROW_STRIPE,d1
        moveq   #-1,d2
        moveq   #IOW_STRT,d0
        bsr     window_io
        movem.l (sp)+,d2-d3
        moveq   #1,d5
        lea     stripe_colours(pc),a2
        moveq   #IOW_BLKT,d0
        bsr     window_region
        bra.s   .done
.ql_colour:
        ; Level 1 consoles have no 24-bit grey. Clear the full field
        ; including the margin when a selection or edit is repainted.
        moveq   #INK_BLACK,d1
        moveq   #IOW_SSTR,d0
        bsr     window_io
        movem.l (sp)+,d2-d3
        moveq   #1,d5
        moveq   #INK_BLACK,d1
        bsr     window_fill_region
.done:
        movem.l (sp)+,d5/a2
        rts

qdos_console_name:
        dc.w    .end-qdos_console_name-2
        dc.b    'con_32x16a0x0'
.end:
        even
console_name:
        dc.w    .end-console_name-2
        dc.b    'con_0000x0000a0000x0000'
.end:
        even
stripe_colours:
        dc.l    ROW_STRIPE,ROW_STRIPE,-1
title_text:
        dc.w    .end-title_text-2
        include "build/version.inc"
.end:
        even
close_text:
        dc.w    CLOSE_WIDTH
        dc.b    '[X]'
        even
back_text:
        dc.w    1
        dc.b    '<'
        even
forward_text:
        dc.w    1
        dc.b    '>'
        even
edit_path_button:
        dc.w    6
        dc.b    '[Path]'
apps_button:
        dc.w    6
        dc.b    '[Apps]'
hidden_device_marker:
        dc.w    1
        dc.b    '-'
        even
choose_device_text:
        dc.w    15
        dc.b    'Choose a device'
        even
favorites_text:
        dc.w    9
        dc.b    'Favorites'
        even
devices_text:
        dc.w    7
        dc.b    'Devices'
        even
refresh_text:
        dc.w    REFRESH_WIDTH
        dc.b    '[R]'
        even
name_text:
        dc.w    4
        dc.b    'Name'
size_text:
        dc.w    4
        dc.b    'Size'
date_text:
        dc.w    8
        dc.b    'Modified'
arrow_up:
        dc.w    1
        dc.b    '^'
        even
arrow_down:
        dc.w    1
        dc.b    'v'
        even
dir_text:
        dc.w    1
        dc.b    '>'
        even
dir_count_text:
        dc.w    10
        dc.b    ' folders, '
        even
file_count_text:
        dc.w    6
        dc.b    ' files'
dir_count_single:
        dc.w    9
        dc.b    ' folder, '
        even
file_count_single:
        dc.w    5
        dc.b    ' file'
        even
initial_text:
        dc.w    .end-initial_text-2
        dc.b    'Click a device to browse.'
.end:
        even
no_devices_text:
        dc.w    .end-no_devices_text-2
        dc.b    'No accessible directory devices.'
.end:
        even
checking_text:
        dc.w    .end-checking_text-2
        dc.b    'Checking '
.end:
        even
scanning_text:
        dc.w    .end-scanning_text-2
        dc.b    'Checking devices...'
.end:
        even
reading_text:
        dc.w    8
        dc.b    'Reading '
error_text:
        dc.w    6
        dc.b    'Error '
error_at_text:
        dc.w    4
        dc.b    ' at '
reason_path_gap:
        dc.w    2
        dc.b    '  '

resize_text:
        dc.w    3
        dc.b    '[/]'
        even
settings_error_text:
        dc.w    15
        dc.b    'Settings error '
        even
settings_reason_text:
        dc.w    10
        dc.b    'Settings: '
