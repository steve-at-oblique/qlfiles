;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_navigation.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Directory location, verified ancestry, and per-window Back/Forward history.
;==============================================================================

;------------------------------------------------------------------------------
; navigation_prefix
; Input: A0 counted full path. Output: D0.W device prefix length, zero on
; malformed input. Modifies D0-D2 and CCR. Accepts registered usage-name
; syntax (one to four letters, unit 1 to 8, underscore).
;------------------------------------------------------------------------------
navigation_prefix:
        moveq   #0,d0
        cmpi.w  #PATH_MAX,(a0)
        bhi.s   .invalid
.next:
        addq.w  #1,d0
        cmpi.w  #DEVICE_NAME_MAX+1,d0
        bhi.s   .invalid
        cmp.w   (a0),d0
        bhs.s   .invalid
        move.b  1(a0,d0.w),d1
        move.b  d1,d2
        andi.b  #$df,d2
        subi.b  #'A',d2
        cmpi.b  #25,d2
        bls.s   .next
        cmpi.w  #2,d0
        blo.s   .invalid
        subi.b  #'1',d1
        cmpi.b  #DEVICE_UNITS-1,d1
        bhi.s   .invalid
        cmpi.b  #'_',2(a0,d0.w)
        bne.s   .invalid
        addq.w  #1,d0
        rts
.invalid:
        moveq   #0,d0
        rts

;------------------------------------------------------------------------------
; navigation_open / navigation_open_favorite
; Input: A0 counted location, A6 state. Output: D0.L QDOS status. Modifies
; D0-D3, A0-A1 and CCR. Normalizes the trailing underscore and resolves DEV.
; A successful Favorite visit selects the matching shortcut. A typed visit
; to a different directory selects its device.
;------------------------------------------------------------------------------
navigation_open:
        moveq   #0,d0
        bra.s   navigation_open_path
navigation_open_favorite:
        moveq   #1,d0
navigation_open_path:
        movem.l d4-d7/a2,-(sp)
        move.b  d0,d7
        movea.l a0,a2
        lea     NEXT_PATH(a6),a1
        move.w  (a0),d0
        cmpi.w  #PATH_MAX,d0
        bhi     .bad_name
        addq.w  #2,d0
        bsr     bytes_copy
        movea.l a2,a0
        bsr.s   navigation_prefix
        tst.w   d0
        beq     .bad_name
        move.w  d0,d4
        move.w  (a2),d5
        cmpi.w  #5,d4
        bne.s   .normalize
        lea     2(a2),a0
        lea     dev_thing_name+2(pc),a1
        moveq   #3,d1
        bsr     name_prefix_equal
        tst.l   d0
        bne.s   .normalize
        moveq   #0,d0
        move.b  5(a2),d0
        subi.w  #'1',d0
        mulu    #PATH_SIZE,d0
        lea     ALIAS_PATHS(a6),a0
        adda.l  d0,a0
        move.w  (a0),d6
        beq     .missing_alias
        sub.w   d4,d5
        add.w   d6,d5
        cmpi.w  #PATH_MAX,d5
        bhi     .bad_name
        lea     NEXT_PATH(a6),a1
        move.w  d5,(a1)+
        addq.l  #2,a0
        move.w  d6,d0
        bsr     bytes_copy
        move.w  d5,d0
        sub.w   d6,d0
        lea     2(a2,d4.w),a0
        bsr     bytes_copy
        lea     NEXT_PATH(a6),a0
        bsr     navigation_prefix
        move.w  d0,d4
.normalize:
        lea     NEXT_PATH(a6),a0
        cmpi.b  #'_',1(a0,d5.w)
        beq.s   .length
        cmpi.w  #PATH_MAX,d5
        beq.s   .bad_name
        move.b  #'_',2(a0,d5.w)
        addq.w  #1,d5
        move.w  d5,(a0)
.length:
        move.w  d5,d0
        sub.w   d4,d0
        cmpi.w  #NAME_MAX+1,d0
        bhi.s   .bad_name
        lea     CURRENT_PATH(a6),a1
        bsr     counted_name_equal
        tst.l   d0
        bne.s   .visit
        bsr     app_reload
        tst.b   d7
        beq.s   .done
        tst.l   d0
        beq.s   .highlight_favorite
        bra.s   .done
.visit:
        move.b  d4,NEXT_ROOT(a6)
        bsr     app_load
        tst.l   d0
        bne.s   .done
        bsr.s   navigation_ancestors
        tst.b   d7
        bne.s   .highlight_favorite
        bsr     navigation_select_drive
        bra.s   .record
.highlight_favorite:
        clr.w   DEVICE_SELECTED(a6)
.record:
        bsr     navigation_record
        bra.s   .done
.bad_name:
        moveq   #ERR_INAM,d0
        bra.s   .error
.missing_alias:
        moveq   #ERR_FDNF,d0
.error:
        bsr     app_load_error
.done:
        movem.l (sp)+,d4-d7/a2
        rts

;------------------------------------------------------------------------------
; navigation_ancestors
; Input: A6 state after loading a full path. Output: verified proper
; ancestor offsets in ascending order. Modifies D0-D3, A0-A1 and CCR.
; Walk the actual directory rows from the root. Opening every underscore
; prefix alone would misclassify sibling folders such as Projects and
; Projects_archive on a host-backed device.
;------------------------------------------------------------------------------
navigation_ancestors:
        movem.l d4-d6,-(sp)
        clr.b   PARENT_DEPTH(a6)
        moveq   #0,d4
        move.b  ROOT_LENGTH(a6),d4
        move.w  CURRENT_PATH(a6),d5
        cmp.w   d5,d4
        bhs.s   .done
        move.b  #SCAN_ANCESTORS,DIRECTORY_MODE(a6)
        moveq   #0,d6
.parent:
        lea     PARENT_LENGTHS(a6),a0
        move.b  d4,(a0,d6.w)
        addq.w  #1,d6
        cmpi.w  #PARENT_MAX,d6
        bhs.s   .save
        move.w  d4,NEXT_PATH(a6)
        clr.w   ANCESTOR_MATCH(a6)
        bsr     directory_scan
        tst.l   d0
        bne.s   .save
        move.w  ANCESTOR_MATCH(a6),d4
        beq.s   .save
        cmp.w   d5,d4
        blo.s   .parent
.save:
        clr.b   DIRECTORY_MODE(a6)
        move.w  d5,NEXT_PATH(a6)
        move.b  d6,PARENT_DEPTH(a6)
.done:
        movem.l (sp)+,d4-d6
        rts

;------------------------------------------------------------------------------
; navigation_crumb
; Input: D0.W zero-based ancestor index, A6 state. Output: D0.L status.
; Modifies D0-D3, A0-A1 and CCR. A successful visit from a Favorite
; selects its physical drive. An existing device selection, including DEV,
; carries through. A failed visit keeps the preceding location and selection.
;------------------------------------------------------------------------------
navigation_crumb:
        move.w  d0,-(sp)
        lea     PARENT_LENGTHS(a6),a0
        moveq   #0,d1
        move.b  (a0,d0.w),d1
        lea     NEXT_PATH(a6),a1
        move.w  d1,(a1)+
        lea     CURRENT_PATH+2(a6),a0
        move.w  d1,d0
        bsr     bytes_copy
        bsr     app_load_same_device
        move.w  (sp)+,d1
        tst.l   d0
        bne.s   .done
        move.b  d1,PARENT_DEPTH(a6)
        bra.s   navigation_record_on_drive
.done:
        rts

;------------------------------------------------------------------------------
; navigation_select_drive
; Input: A6 state with a committed physical path and root length. Output:
; DEVICE_SELECTED contains the physical device's counted sidebar name.
; Modifies D0, A0-A1 and CCR. Call after a successful directory load.
;------------------------------------------------------------------------------
navigation_select_drive:
        moveq   #0,d0
        move.b  ROOT_LENGTH(a6),d0
        move.w  d0,DEVICE_SELECTED(a6)
        lea     CURRENT_PATH+2(a6),a0
        lea     DEVICE_SELECTED+2(a6),a1
        bra     bytes_copy

;------------------------------------------------------------------------------
; navigation_record / navigation_record_on_drive
; Input: A6 state after a successful ordinary navigation. Output: D0.L zero.
; Modifies D0-D3, A0-A1 and CCR. The on-drive entry replaces a Favorite
; highlight with its physical drive while preserving any selected device.
; Same-directory visits update the current snapshot. A different directory
; discards Forward and drops the oldest entry when the buffer fills.
;------------------------------------------------------------------------------
navigation_record_on_drive:
        tst.w   DEVICE_SELECTED(a6)
        bne.s   navigation_record
        bsr.s   navigation_select_drive
navigation_record:
        move.l  d4,-(sp)
        moveq   #0,d4
        tst.w   HISTORY_COUNT(a6)
        beq.s   .append
        move.w  HISTORY_INDEX(a6),d4
        move.w  d4,d0
        bsr     navigation_at
        lea     CURRENT_PATH(a6),a1
        bsr     counted_name_equal
        tst.l   d0
        beq.s   .store
        addq.w  #1,d4
        cmpi.w  #HISTORY_MAX,d4
        blo.s   .append
        subq.w  #1,d4
        lea     HISTORY(a6),a1
        lea     NAV_SIZE(a1),a0
        move.w  #(HISTORY_MAX-1)*NAV_SIZE,d0
        bsr     bytes_copy
.append:
        move.w  d4,HISTORY_INDEX(a6)
        move.w  d4,d0
        addq.w  #1,d0
        move.w  d0,HISTORY_COUNT(a6)
.store:
        move.w  d4,d0
        bsr.s   navigation_at
        movea.l a0,a1
        lea     CURRENT_PATH(a6),a0
        moveq   #PATH_SIZE/2-1,d0
.copy_path:
        move.w  (a0)+,(a1)+
        dbra    d0,.copy_path
        move.l  DEVICE_SELECTED(a6),(a1)+
        move.l  DEVICE_SELECTED+4(a6),(a1)+
        move.b  ROOT_LENGTH(a6),(a1)+
        move.b  PARENT_DEPTH(a6),(a1)+
        lea     PARENT_LENGTHS(a6),a0
        moveq   #PARENT_MAX,d0
        bsr     bytes_copy
        move.l  (sp)+,d4
        moveq   #0,d0
        rts

;------------------------------------------------------------------------------
; navigation_at
; Input: D0.W initialized history index, A6 state. Output: A0 entry.
; Modifies D0 and CCR.
;------------------------------------------------------------------------------
navigation_at:
        mulu    #NAV_SIZE,d0
        lea     HISTORY(a6),a0
        adda.l  d0,a0
        rts

;------------------------------------------------------------------------------
; navigation_step
; Input: D0.W -1 Back or +1 Forward, A6 state. Output: D0.L status.
; Modifies D0-D3, A0-A1 and CCR. A failed visit leaves the cursor in place.
;------------------------------------------------------------------------------
navigation_step:
        movem.l d4/a2,-(sp)
        add.w   HISTORY_INDEX(a6),d0
        cmp.w   HISTORY_COUNT(a6),d0
        bhs.s   .idle
        move.w  d0,d4
        bsr.s   navigation_at
        movea.l a0,a2
        move.b  NAV_ROOT(a0),NEXT_ROOT(a6)
        lea     NEXT_PATH(a6),a1
        move.w  (a0),d0
        addq.w  #2,d0
        bsr     bytes_copy
        bsr     app_load
        tst.l   d0
        bne.s   .done
        move.w  d4,HISTORY_INDEX(a6)
        move.l  NAV_DEVICE(a2),DEVICE_SELECTED(a6)
        move.l  NAV_DEVICE+4(a2),DEVICE_SELECTED+4(a6)
        move.b  NAV_DEPTH(a2),PARENT_DEPTH(a6)
        lea     NAV_PARENTS(a2),a0
        lea     PARENT_LENGTHS(a6),a1
        moveq   #PARENT_MAX,d0
        bsr     bytes_copy
.idle:
        moveq   #0,d0
.done:
        movem.l (sp)+,d4/a2
        rts

;------------------------------------------------------------------------------
; window_draw_navigation
; Input: A6 state. Output: available toolbar controls and current location.
; Modifies D0-D3, A0-A1 and CCR. The breadcrumb uses the original path bytes,
; replacing the underscore only at each verified ancestor boundary.
;------------------------------------------------------------------------------
window_draw_navigation:
        moveq   #INK_BLACK,d1
        moveq   #IOW_SSTR,d0
        bsr     window_io
        moveq   #INK_WHITE,d1
        bsr     window_ink
        tst.w   HISTORY_INDEX(a6)
        beq.s   .forward
        lea     back_text(pc),a1
        moveq   #BACK_COL,d1
        moveq   #LOCATION_ROW,d2
        bsr     window_text
.forward:
        move.w  HISTORY_INDEX(a6),d0
        addq.w  #1,d0
        cmp.w   HISTORY_COUNT(a6),d0
        bhs.s   .parent
        lea     forward_text(pc),a1
        moveq   #FORWARD_COL,d1
        moveq   #LOCATION_ROW,d2
        bsr     window_text
.parent:
        tst.b   PARENT_DEPTH(a6)
        beq.s   .path
        lea     arrow_up(pc),a1
        moveq   #UP_COL,d1
        moveq   #LOCATION_ROW,d2
        bsr     window_text
.path:
        lea     CURRENT_PATH(a6),a0
        move.w  (a0)+,d0
        beq.s   .choose
        lea     TEXT_BUFFER(a6),a1
        moveq   #PATH_MAX,d1
        bsr     format_name
        lea     TEXT_BUFFER(a6),a1
        move.w  CURRENT_PATH(a6),d3
        moveq   #0,d0
        move.b  PARENT_DEPTH(a6),d0
        beq.s   .write
        subq.w  #1,d3                           ; omit the current leaf's terminator
        subq.w  #1,d0
        lea     PARENT_LENGTHS(a6),a0
.boundary:
        moveq   #0,d1
        move.b  (a0)+,d1
        subq.w  #1,d1
        move.b  #'>',(a1,d1.w)
        dbra    d0,.boundary
.write:
        moveq   #LOCATION_COL,d1
        moveq   #LOCATION_ROW,d2
        bra     window_write
.choose:
        moveq   #LOCATION_COL,d1
        moveq   #LOCATION_ROW,d2
        lea     choose_device_text(pc),a1
        bra     window_text

;------------------------------------------------------------------------------
; window_breadcrumb_hit
; Input: D4.W toolbar column, A6 state. Output: D0.W selected ancestor
; index, or -1 for location editing. Modifies D0-D1, A0 and CCR.
;------------------------------------------------------------------------------
window_breadcrumb_hit:
        move.w  d4,d1
        subi.w  #LOCATION_COL,d1
        moveq   #0,d0
        lea     PARENT_LENGTHS(a6),a0
.next:
        cmp.b   PARENT_DEPTH(a6),d0
        bhs.s   .edit
        cmp.b   (a0)+,d1
        blo.s   .done
        addq.w  #1,d0
        bra.s   .next
.edit:
        moveq   #-1,d0
.done:
        rts
