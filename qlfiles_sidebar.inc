;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_sidebar.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Favorites and hidden-device preferences, with separate sidebar viewports.
;==============================================================================

;------------------------------------------------------------------------------
; favorite_at
; Input: D0.W zero-based record index, A6 state. Output: A0 favorite.
; Modifies D0.L, A0 and CCR. Caller bounds-checks the index.
;------------------------------------------------------------------------------
favorite_at:
        mulu    #FAVORITE_SIZE,d0
        lea     FAVORITES(a6),a0
        adda.l  d0,a0
        rts

;------------------------------------------------------------------------------
; favorite_find
; Input: A0 counted path, A6 state. Output: D0.W index, or FAVORITE_COUNT
; if absent. Modifies D0-D3, A0-A1 and CCR. Uses native case folding.
;------------------------------------------------------------------------------
favorite_find:
        movem.l d4/a2,-(sp)
        movea.l a0,a2
        moveq   #0,d4
.next:
        cmp.w   FAVORITE_COUNT(a6),d4
        bhs.s   .done
        move.w  d4,d0
        bsr.s   favorite_at
        lea     FAVORITE_PATH(a0),a0
        movea.l a2,a1
        bsr     counted_name_equal
        tst.l   d0
        beq.s   .done
        addq.w  #1,d4
        bra.s   .next
.done:
        moveq   #0,d0
        move.w  d4,d0
        movem.l (sp)+,d4/a2
        rts

;------------------------------------------------------------------------------
; favorite_prompt_current / favorite_prompt_directory
; Input: A6 state. For a selected directory, A2 cached row. Output: prompts
; for the Favorite's display name with its leaf as the default, and stages
; its real path. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
favorite_prompt_current:
        lea     CURRENT_PATH(a6),a0
        move.w  (a0),d0
        beq.s   .done
        lea     2(a0),a1
        moveq   #0,d1
        move.b  PARENT_DEPTH(a6),d1
        beq.s   favorite_prompt_add             ; keep the device root name
        subq.w  #1,d1
        move.l  a0,-(sp)
        lea     PARENT_LENGTHS(a6),a0
        moveq   #0,d2
        move.b  (a0,d1.w),d2
        movea.l (sp)+,a0
        adda.w  d2,a1
        sub.w   d2,d0
        subq.w  #1,d0
        bra.s   favorite_prompt_add
.done:
        rts

favorite_prompt_directory:
        bsr     action_row_path
        lea     ACTION_PATH(a6),a0
        move.w  (a0),d0
        move.b  #'_',2(a0,d0.w)
        addq.w  #1,(a0)
        lea     ROW_NAME(a2),a1
        moveq   #0,d0
        move.b  ROW_NAME_LEN(a2),d0

;------------------------------------------------------------------------------
; favorite_prompt_add
; Input: A0 counted path, A1 default label bytes, D0.W label length, A6 state.
; Output: staged preference edit and name dialog. Modifies D0-D3, A0-A1, CCR.
;------------------------------------------------------------------------------
favorite_prompt_add:
        move.l  a0,-(sp)
        movea.l a1,a0
        lea     EDIT_NAME(a6),a1
        move.w  d0,(a1)+
        move.w  d0,EDIT_CURSOR(a6)
        bsr     bytes_copy
        movea.l (sp)+,a0
        lea     CONFIG_TARGET(a6),a1
        move.w  (a0),d0
        addq.w  #2,d0
        bsr     bytes_copy
        move.w  #NAME_MAX,EDIT_LIMIT(a6)
        moveq   #POP_FAVORITE_ADD,d0
        bra     popup_dialog

;------------------------------------------------------------------------------
; favorite_target
; Input: SIDEBAR_TARGET favorite index, A6 state. Output: captures its path
; as a stable preference edit key. Modifies D0, A0-A1 and CCR.
;------------------------------------------------------------------------------
favorite_target:
        move.w  SIDEBAR_TARGET(a6),d0
        bsr     favorite_at
        lea     CONFIG_EXPECT_NAME(a6),a1
        move.w  (a0),d0
        addq.w  #2,d0
        move.l  a0,-(sp)
        bsr     bytes_copy
        movea.l (sp)+,a0
        lea     FAVORITE_PATH(a0),a0
        lea     CONFIG_TARGET(a6),a1
        move.w  (a0),d0
        addq.w  #2,d0
        bra     bytes_copy

;------------------------------------------------------------------------------
; favorite_edit
; Input: A6 state with CONFIG_TARGET, CONFIG_UPDATE operation, and EDIT_NAME
; for Add/Rename. Output: D0.L status, affected row in SIDEBAR_TARGET.
; Modifies D0-D3, A0-A1 and CCR. Called with the latest preferences loaded
; under the shared lock. Rejects duplicate paths and stale label edits.
;------------------------------------------------------------------------------
favorite_edit:
        lea     CONFIG_TARGET(a6),a0
        bsr     favorite_find
        move.w  d0,SIDEBAR_TARGET(a6)
        cmpi.b  #CONFIG_FAVORITE_ADD,CONFIG_UPDATE(a6)
        beq     .add
        cmp.w   FAVORITE_COUNT(a6),d0
        bhs     .changed_elsewhere
        bsr     favorite_at
        lea     CONFIG_EXPECT_NAME(a6),a1
        move.w  (a1)+,d1
        cmp.w   (a0)+,d1
        bne     .changed_elsewhere
        subq.w  #1,d1
.compare:
        cmpm.b  (a0)+,(a1)+
        bne     .changed_elsewhere
        dbra    d1,.compare
        move.w  SIDEBAR_TARGET(a6),d0
        cmpi.b  #CONFIG_FAVORITE_RENAME,CONFIG_UPDATE(a6)
        beq.s   .rename
        cmpi.b  #CONFIG_FAVORITE_REMOVE,CONFIG_UPDATE(a6)
        beq.s   .remove
        moveq   #-1,d1
        cmpi.b  #CONFIG_FAVORITE_UP,CONFIG_UPDATE(a6)
        beq.s   .move
        moveq   #1,d1
        bra.s   .move
.add:
        cmp.w   FAVORITE_COUNT(a6),d0
        blo     .exists
        cmpi.w  #FAVORITE_MAX,d0
        bhs.s   .full
        bsr     favorite_at
        lea     FAVORITE_PATH(a0),a1
        lea     CONFIG_TARGET(a6),a0
        move.w  (a0),d0
        addq.w  #2,d0
        bsr     bytes_copy
        addq.w  #1,FAVORITE_COUNT(a6)
        move.w  SIDEBAR_TARGET(a6),d0
.rename:
        bsr     favorite_at
        movea.l a0,a1
        lea     EDIT_NAME(a6),a0
        move.w  (a0),d0
        addq.w  #2,d0
        bsr     bytes_copy
        bra.s   .done
.remove:
        move.w  FAVORITE_COUNT(a6),d1
        subq.w  #1,d1
        move.w  d1,FAVORITE_COUNT(a6)
        sub.w   d0,d1
        mulu    #FAVORITE_SIZE,d1
        bsr     favorite_at
        movea.l a0,a1
        lea     FAVORITE_SIZE(a0),a0
        move.w  d1,d0
        bsr     bytes_copy
        bra.s   .done
.move:
        add.w   d0,d1
        cmp.w   FAVORITE_COUNT(a6),d1
        bhs.s   .done
        bsr     favorite_at
        movea.l a0,a1
        move.w  d1,SIDEBAR_TARGET(a6)
        move.w  d1,d0
        bsr     favorite_at
        moveq   #FAVORITE_SIZE/2-1,d0
.swap:
        move.w  (a0),d2
        move.w  (a1),(a0)+
        move.w  d2,(a1)+
        dbra    d0,.swap
.done:
        moveq   #0,d0
        rts
.full:
        moveq   #ERR_ORNG,d0
        rts
.exists:
        moveq   #ERR_FEX,d0
        rts
.changed_elsewhere:
        move.l  #FAVORITE_CHANGED,d0
        rts

;------------------------------------------------------------------------------
; favorite_reveal
; Input: SIDEBAR_TARGET favorite index, A6 state. Output: scrolls the
; Favorites section if needed. Modifies D0-D2, A0 and CCR.
;------------------------------------------------------------------------------
favorite_reveal:
        move.w  SIDEBAR_TARGET(a6),d0
        sub.w   FAVORITE_FIRST(a6),d0
        bmi.s   .scroll
        cmp.w   FAVORITE_ROWS(a6),d0
        blo.s   .done
        sub.w   FAVORITE_ROWS(a6),d0
        addq.w  #1,d0
.scroll:
        ext.l   d0
        bra     sidebar_scroll_favorites
.done:
        rts

;------------------------------------------------------------------------------
; sidebar_hidden
; Input: A0 counted device name, A6 state. Output: A0 matching hidden record
; or zero. Modifies D0-D3, A0-A1 and CCR. Names use uppercase driver spelling.
;------------------------------------------------------------------------------
sidebar_hidden:
        move.w  HIDDEN_COUNT(a6),d0
        beq.s   .absent
        move.w  (a0)+,d1
        lea     HIDDEN_DEVICES(a6),a1
        subq.w  #1,d0
.next:
        cmp.w   (a1),d1
        bne.s   .advance
        moveq   #0,d2
.compare:
        move.b  (a0,d2.w),d3
        cmp.b   2(a1,d2.w),d3
        bne.s   .advance
        addq.w  #1,d2
        cmp.w   d1,d2
        blo.s   .compare
        movea.l a1,a0
        rts
.advance:
        addq.l  #HIDDEN_SIZE,a1
        dbra    d0,.next
.absent:
        suba.l  a0,a0
        rts

;------------------------------------------------------------------------------
; sidebar_device_preference
; Input: CONFIG_TARGET device name, CONFIG_UPDATE action, A6 state. Output:
; D0.L status. Modifies D0-D3, A0-A1 and CCR. Uses the requested visibility
; even if another instance edited the device after the menu was opened.
;------------------------------------------------------------------------------
sidebar_device_preference:
        lea     CONFIG_TARGET(a6),a0
        bsr.s   sidebar_hidden
        cmpi.b  #CONFIG_DEVICE_SHOW,CONFIG_UPDATE(a6)
        beq.s   .show
        move.l  a0,d0
        bne.s   .done
        move.w  HIDDEN_COUNT(a6),d0
        cmpi.w  #HIDDEN_MAX,d0
        bhs.s   .full
        mulu    #HIDDEN_SIZE,d0
        lea     HIDDEN_DEVICES(a6),a1
        adda.l  d0,a1
        move.l  CONFIG_TARGET(a6),(a1)+
        move.l  CONFIG_TARGET+4(a6),(a1)
        addq.w  #1,HIDDEN_COUNT(a6)
        bra.s   .done
.show:
        move.l  a0,d0
        beq.s   .done
        movea.l a0,a1
        addq.l  #HIDDEN_SIZE,a0
        subq.w  #1,HIDDEN_COUNT(a6)
        move.w  HIDDEN_COUNT(a6),d0
        mulu    #HIDDEN_SIZE,d0
        move.l  a0,-(sp)
        lea     HIDDEN_DEVICES(a6),a0
        adda.l  d0,a0
        suba.l  a1,a0
        move.w  a0,d0
        movea.l (sp)+,a0
        bsr     bytes_copy
.done:
        moveq   #0,d0
        rts
.full:
        moveq   #ERR_ORNG,d0
        rts

;------------------------------------------------------------------------------
; sidebar_device_target
; Input: SIDEBAR_TARGET raw device index, A6 state. Output: stages the
; device key in CONFIG_TARGET, returns D0.B CONFIG_DEVICE_HIDE or SHOW.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
sidebar_device_target:
        move.w  SIDEBAR_TARGET(a6),d0
        bsr     device_at
        move.l  (a0),CONFIG_TARGET(a6)
        move.l  4(a0),CONFIG_TARGET+4(a6)
        bsr     sidebar_hidden
        move.l  a0,d0
        bne.s   .hidden
        moveq   #CONFIG_DEVICE_HIDE,d0
        rts
.hidden:
        moveq   #CONFIG_DEVICE_SHOW,d0
        rts

;------------------------------------------------------------------------------
; sidebar_layout
; Input: WIN_ROWS, FAVORITE_COUNT, A6 state. Output: heights of both sections,
; including a blank row after populated Favorites and room for at least
; two Device rows. Modifies D0-D2, A0 and CCR, clamps the Favorites viewport.
;------------------------------------------------------------------------------
sidebar_layout:
        move.w  WIN_ROWS(a6),d0
        subi.w  #FAV_BODY_ROW+2+FOOTER_ROWS,d0   ; heading and gap
        lsr.w   #1,d0
        move.w  FAVORITE_COUNT(a6),d1
        bne.s   .clamp
        moveq   #1,d1
.clamp:
        cmp.w   d0,d1
        bls.s   .save
        move.w  d0,d1
.save:
        move.w  d1,FAVORITE_ROWS(a6)
        addq.w  #DEV_HEADING_ROW,d1
        tst.w   FAVORITE_COUNT(a6)
        beq.s   .device_start
        addq.w  #1,d1                          ; spacer follows the Favorites viewport
.device_start:
        move.w  d1,SIDE_DEV_ROW(a6)
        move.w  WIN_ROWS(a6),d0
        subq.w  #FOOTER_ROWS,d0
        sub.w   d1,d0
        move.w  d0,SIDE_ROWS(a6)
        moveq   #0,d0
        bra     sidebar_scroll_favorites

;------------------------------------------------------------------------------
; sidebar_devices_changed / sidebar_recount_devices / sidebar_device_at
; Input: A6 state. Lookup also takes D0.W visible index.
; Output: Changed requests a full repaint after a preference or layout
; change. Recount recomputes and clamps the device viewport without forcing
; a full repaint when discovery resets the first row to zero. Lookup returns
; A0 raw device row or zero and D0.W raw index on success. Modifies D0-D3,
; A0-A1 and CCR. Discovery always keeps the complete raw vector for DEV
; alias resolution, independent of user visibility.
;------------------------------------------------------------------------------
sidebar_devices_changed:
        st      DRAW_PENDING(a6)
sidebar_recount_devices:
        move.w  DEVICES+VEC_COUNT(a6),d0
        tst.b   SHOW_HIDDEN(a6)
        bne.s   .save
        tst.w   HIDDEN_COUNT(a6)
        beq.s   .save
        movem.l d4-d6,-(sp)
        moveq   #-1,d6                          ; count every visible row
        bsr.s   sidebar_scan_devices
        move.w  d4,d0
        movem.l (sp)+,d4-d6
.save:
        move.w  d0,SIDE_DEV_COUNT(a6)
        moveq   #0,d0
        bra     window_scroll_devices

sidebar_device_at:
        cmp.w   SIDE_DEV_COUNT(a6),d0
        bhs.s   .absent
        tst.b   SHOW_HIDDEN(a6)
        bne.s   .direct
        tst.w   HIDDEN_COUNT(a6)
        bne.s   .filter
.direct:
        move.w  d0,d1
        bsr     device_at
        move.w  d1,d0
        rts
.filter:
        movem.l d4-d6,-(sp)
        move.w  d0,d6
        bsr.s   sidebar_scan_devices
        move.w  d5,d0
        bsr     device_at
        move.w  d5,d0
        movem.l (sp)+,d4-d6
        rts
.absent:
        suba.l  a0,a0
        rts

;------------------------------------------------------------------------------
; sidebar_scan_devices
; Input: D6.W desired visible index (or -1 to count all), A6 state.
; Output: D4.W number of visible rows visited before the match or end, D5.W
; matching raw index. Modifies D0-D5, A0-A1 and CCR.
;------------------------------------------------------------------------------
sidebar_scan_devices:
        moveq   #0,d4
        moveq   #0,d5
.next:
        cmp.w   DEVICES+VEC_COUNT(a6),d5
        bhs.s   .done
        move.w  d5,d0
        bsr     device_at
        bsr     sidebar_hidden
        move.l  a0,d0
        bne.s   .skip
        cmp.w   d6,d4
        beq.s   .done
        addq.w  #1,d4
.skip:
        addq.w  #1,d5
        bra.s   .next
.done:
        rts

;------------------------------------------------------------------------------
; sidebar_scroll_favorites
; Input: D0.L signed row delta, A6 state. Output: clamps FAVORITE_FIRST and
; schedules redraw if it moves. Modifies D0-D2, A0 and CCR.
;------------------------------------------------------------------------------
sidebar_scroll_favorites:
        lea     FAVORITE_FIRST(a6),a0
        move.w  FAVORITE_COUNT(a6),d1
        move.w  FAVORITE_ROWS(a6),d2
        bra     window_scroll_sidebar

;------------------------------------------------------------------------------
; window_draw_favorites
; Input: A6 state, empty sidebar viewport. Output: one clipped label per
; visible favorite. Modifies D0-D3, A0-A1 and CCR. Preserves caller's D4-D7.
;------------------------------------------------------------------------------
window_draw_favorites:
        movem.l d4-d6/a2,-(sp)
        moveq   #DEV_BODY_ROW-2,d4
        move.w  FAVORITE_FIRST(a6),d5
        move.w  FAVORITE_ROWS(a6),d6
        addq.w  #FAV_BODY_ROW,d6
.next:
        cmp.w   d6,d4
        bhs.s   .done
        cmp.w   FAVORITE_COUNT(a6),d5
        bhs.s   .done
        move.w  d5,d0
        bsr     favorite_at
        movea.l a0,a2
        moveq   #1,d0
        tst.w   DEVICE_SELECTED(a6)
        bne.s   .ink
        lea     FAVORITE_PATH(a0),a0
        lea     CURRENT_PATH(a6),a1
        bsr     counted_name_equal
.ink:
        bsr     window_sidebar_ink
        movea.l a2,a0
        moveq   #0,d1
        move.w  SIDE_WIDTH(a6),d1
        subi.w  #SCROLL_PIXELS+CHAR_W,d1
        divu    #CHAR_W,d1
        lea     TEXT_BUFFER(a6),a1
        move.w  (a0)+,d0
        bsr     format_name
        lea     TEXT_BUFFER(a6),a0
        suba.l  a0,a1
        move.w  a1,d3
        movea.l a0,a1
        moveq   #1,d1
        move.w  d4,d2
        bsr     window_write
        addq.w  #1,d4
        addq.w  #1,d5
        bra.s   .next
.done:
        movem.l (sp)+,d4-d6/a2
        rts
