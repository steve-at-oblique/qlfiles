;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_devices.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Snapshots the QDOS or SMSQ/E directory driver list and verifies accessible units.
;==============================================================================

; QDOS/SMS Reference Manual sections 7 and 18 and SMSQ/E keys/iod.
; SYS_FSDL entries point to the I/O linkage field.
SYS_FSDL        equ     $48
SYS_FSDD        equ     $100
SYS_FSD_COUNT   equ     16
IOD_IOLK        equ     $18
IOD_DNUS        equ     $3c
SERNET_ID       equ     $40                     ; fixed signature in SERNET driver linkage
IOD_DNAM        equ     $42
IOD_DRLK        equ     $10
IOD_DNUM        equ     $14
IOD_MAP         equ     $40
SYS_THGL        equ     $b8

DRV_LENGTH      equ     0                       ; word usage-name length
DRV_NAME        equ     2                       ; four name bytes, uppercase
DRV_KIND        equ     6                       ; byte DRV_*
DRV_UNITS       equ     7                       ; byte initialized RAM unit mask
DRV_SIZE        equ     8
DRV_RAM         equ     1
DRV_ALIAS       equ     2
DRV_EXCLUDED    equ     3                       ; reserve usage name without probing

; DEV extension Thing parameter conventions, from SMSQ/E keys/thg.
TH_CODE         equ     $18
TH_LINK_THING   equ     $10
TH_TYPE         equ     $04
TH_ENTRY        equ     $08
TH_RETURN_STR   equ     $2100
TH_RETURN_BYTE  equ     $2008

;------------------------------------------------------------------------------
; devices_refresh
; Input: A6 state. Output: D0.L status. Modifies D0-D3, A0-A1 and CCR.
; Retains the visible table until the staged scan completes. The two staging
; vectors are owned by the job and released on completion, failure or exit.
;------------------------------------------------------------------------------
devices_refresh:
        movem.l d4-d5/a2,-(sp)
        tst.l   SCAN_DRIVERS+VEC_DATA(a6)
        bne.s   .pending
        st      DRAW_PENDING(a6)               ; paint even if the initial scan cannot start
        bsr     devices_close_probe
        tst.l   d0
        bne.s   .failed
        lea     SCAN_DRIVERS(a6),a2
        moveq   #VEC_FIRST_CAP,d4
        moveq   #DRV_SIZE,d5
.allocate:
        bsr.s   devices_allocate
        tst.l   d0
        bne.s   .failed
        movea.l a2,a0
        bsr     devices_snapshot
        tst.l   d0
        beq.s   .allocate_rows
        bsr     vector_free
        tst.l   d0
        bne.s   .failed
        add.w   d4,d4
        bcc.s   .allocate
        moveq   #ERR_ORNG,d0
        bra.s   .failed
.allocate_rows:
        move.w  VEC_COUNT(a2),d4
        mulu    #DEVICE_UNITS,d4
        cmpi.l  #VEC_MAX_CAP,d4
        bhi.s   .too_many
        lea     NEXT_DEVICES(a6),a2
        moveq   #DEV_SIZE,d5
        bsr.s   devices_allocate
        tst.l   d0
        bne.s   .failed
        ; Only resolved aliases write a path. Start every staged slot
        ; empty, including when DEV is absent or skipped. Keep the live
        ; paths paired with the visible rows until devices_commit.
        lea     NEXT_ALIAS_PATHS(a6),a0
        moveq   #DEVICE_UNITS-1,d0
.clear_alias:
        clr.w   (a0)
        lea     PATH_SIZE(a0),a0
        dbra    d0,.clear_alias
        clr.w   SCAN_DRIVER(a6)
        clr.w   SCAN_ALIAS(a6)
        move.w  #1,SCAN_UNIT(a6)
.pending:
        moveq   #0,d0
        bra.s   .done
.too_many:
        moveq   #ERR_ORNG,d0
.failed:
        bsr     devices_error
.done:
        movem.l (sp)+,d4-d5/a2
        rts

;------------------------------------------------------------------------------
; devices_allocate
; Input: A2 empty vector, D4.W capacity, D5.W element size. Output: D0.L
; status. Modifies D0-D3, A0-A1 and CCR. On success A2 owns the allocation.
; A zero-capacity vector needs no allocation.
;------------------------------------------------------------------------------
devices_allocate:
        moveq   #0,d0
        tst.w   d4
        beq.s   .done
        move.w  d4,d1
        mulu    d5,d1
        bsr     heap_allocate
        tst.l   d0
        bne.s   .done
        move.l  a0,VEC_DATA(a2)
        move.w  d4,VEC_CAP(a2)
.done:
        rts

;------------------------------------------------------------------------------
; devices_snapshot
; Input: A6 state and A0 driver vector. Output: D0.L zero or ERR_ORNG when full.
; Modifies D0, A1 and CCR. Copies driver names and initialized RAM units under
; supervisor protection. The callback retains no OS pointers and does no I/O.
;------------------------------------------------------------------------------
devices_snapshot:
        tst.b   QDOS_HOST(a6)
        beq.s   .sms
        lea     devices_qdos(pc),a1
        bra     qdos_system_read
.sms:
        moveq   #SMS_XTOP,d0
        trap    #1
        moveq   #0,d0
        bra.s   devices_collect
; devices_qdos / devices_collect
; Input: A6 system variables, A0 driver vector. D0 selects the driver
; layout (zero for SMSQ/E, set here for QDOS). Output and side effects
; as for devices_snapshot. Preserve D7 while using it for the selector.
devices_qdos:
        moveq   #-1,d0
devices_collect:
        movem.l d1-d7/a1-a4,-(sp)
        move.l  d0,d7
        movea.l VEC_DATA(a0),a2
        clr.w   VEC_COUNT(a0)
        lea     SYS_FSDL(a6),a4
.next_driver:
        move.l  (a4),d0
        beq     .complete
        movea.l d0,a4
        lea     IOD_DNUS-IOD_IOLK(a4),a1
        move.w  (a1)+,d4
        beq.s   .next_driver
        cmpi.w  #DEVICE_NAME_MAX,d4
        bhi.s   .next_driver

        moveq   #0,d5
        move.w  d4,d6
.name_byte:
        move.b  (a1)+,d1
        andi.b  #$df,d1
        cmpi.b  #'A',d1
        blo.s   .next_driver
        cmpi.b  #'Z',d1
        bhi.s   .next_driver
        lsl.l   #8,d5
        move.b  d1,d5
        subq.w  #1,d6
        bne.s   .name_byte
        moveq   #DEVICE_NAME_MAX,d6
        sub.w   d4,d6
        lsl.w   #3,d6
        lsl.l   d6,d5

        ; IOA.OPEN resolves a colliding usage name to its first driver.
        movea.l VEC_DATA(a0),a1
.check_alias:
        cmpa.l  a2,a1
        beq.s   .save_driver
        cmp.l   DRV_NAME(a1),d5
        beq.s   .next_driver
        adda.w  #DRV_SIZE,a1
        bra.s   .check_alias
.save_driver:
        move.w  VEC_COUNT(a0),d0
        cmp.w   VEC_CAP(a0),d0
        bhs     .full
        move.w  d4,DRV_LENGTH(a2)
        move.l  d5,DRV_NAME(a2)
        clr.w   DRV_KIND(a2)

        ; QL and IP network linkages use the space at IOD_DNAM for
        ; I/O vectors. Match the full zero-padded usage name so NFA
        ; and other longer names remain eligible for discovery.
        cmpi.l  #'N'<<24,d5
        beq.s   .exclude
        cmpi.l  #'I'<<24,d5
        beq.s   .exclude
        tst.b   d7
        beq.s   .extended
        ; QDOS guarantees only the usage name. RD 2.11 uses the same
        ; drive map field as SMSQ/E. Never open RAM units to discover them.
        ; Explicit paths remain usable even for an excluded device.
        cmpi.l  #'MDV'<<8,d5
        beq.s   .exclude
        cmpi.l  #'RAM'<<8,d5
        beq.s   .ram_units
        cmpi.l  #'DEV'<<8,d5
        beq.s   .exclude
        cmpi.l  #'PTH'<<8,d5
        beq.s   .exclude
        cmpi.l  #'SUB'<<8,d5
        beq.s   .exclude
        cmpi.l  #'SNET',d5
        bne     .saved
        bra.s   .exclude
.extended:
        ; SERNET 2.18-3.01 uses a signature overlapping IOD_DNAM.
        cmpi.l  #'SNET',SERNET_ID-IOD_IOLK(a4)
        bne.s   .standard
.exclude:
        ; Reserve the name so a later duplicate cannot trigger an open.
        move.b  #DRV_EXCLUDED,DRV_KIND(a2)
        bra.s   .saved
.standard:
        ; Use the original name so renaming a driver cannot change its class.
        cmpi.w  #3,IOD_DNAM-IOD_IOLK(a4)
        bne.s   .saved
        move.l  IOD_DNAM+2-IOD_IOLK(a4),d0
        andi.l  #$ffffff00,d0
        cmpi.l  #'PTH'<<8,d0                    ; search list, not a directory root
        beq.s   .exclude
        cmpi.l  #'SUB'<<8,d0                    ; SUB 0.06 only translates single-record reads
        beq.s   .exclude
        cmpi.l  #'DEV'<<8,d0
        bne.s   .check_ram
        move.b  #DRV_ALIAS,DRV_KIND(a2)
        bra.s   .saved
.check_ram:
        cmpi.l  #'RAM'<<8,d0
        bne.s   .saved
.ram_units:
        move.b  #DRV_RAM,DRV_KIND(a2)
        lea     SYS_FSDD(a6),a1
        moveq   #SYS_FSD_COUNT-1,d3
.next_unit:
        move.l  (a1)+,d0
        beq.s   .skip_unit
        movea.l d0,a3
        cmpa.l  IOD_DRLK(a3),a4
        bne.s   .skip_unit
        tst.l   IOD_MAP(a3)                     ; allocated map, not just a drive block
        beq.s   .skip_unit
        moveq   #0,d0
        move.b  IOD_DNUM(a3),d0
        subq.w  #1,d0
        cmpi.w  #DEVICE_UNITS,d0
        bhs.s   .skip_unit
        bset    d0,DRV_UNITS(a2)
.skip_unit:
        dbra    d3,.next_unit
.saved:
        addq.w  #1,VEC_COUNT(a0)
        adda.w  #DRV_SIZE,a2
        bra     .next_driver
.full:
        moveq   #ERR_ORNG,d0
        bra.s   .return
.complete:
        moveq   #0,d0
.return:
        movem.l (sp)+,d1-d7/a1-a4
        rts

;------------------------------------------------------------------------------
; devices_skipped
; Input: A2 snapshot entry, A6 state. Output: D0.W nonzero for an exact
; usage-name match. Modifies D0-D3, A0-A1 and CCR. The original EXEC stack
; above the state stays valid for the job's lifetime. Read its counted
; command after the channel IDs once per driver, in user mode.
;------------------------------------------------------------------------------
devices_skipped:
        moveq   #'S',d3
        bsr     exec_option
        tst.l   d1
        ble.s   .keep
.token:
        moveq   #0,d2
.space:
        cmpa.l  a1,a0
        bhs.s   .keep
        cmpi.b  #' ',(a0)+
        beq.s   .space
        subq.l  #1,a0
.match:
        cmpa.l  a1,a0
        bhs.s   .end
        move.b  (a0)+,d3
        cmpi.b  #',',d3
        beq.s   .end
        cmpi.b  #' ',d3
        beq.s   .trailing
        cmp.w   DRV_LENGTH(a2),d2
        bhs.s   .discard
        andi.b  #$df,d3
        cmp.b   DRV_NAME(a2,d2.w),d3
        bne.s   .discard
        addq.w  #1,d2
        bra.s   .match
.trailing:
        cmpa.l  a1,a0
        bhs.s   .end
        cmpi.b  #' ',(a0)
        bne.s   .delimiter
        addq.l  #1,a0
        bra.s   .trailing
.delimiter:
        cmpi.b  #',',(a0)+
        bne.s   .discard
.end:
        cmp.w   DRV_LENGTH(a2),d2
        bne.s   .token
        moveq   #1,d0
        rts
.discard:
        cmpa.l  a1,a0
        bhs.s   .keep
        cmpi.b  #',',(a0)+
        bne.s   .discard
        bra.s   .token
.keep:
        moveq   #0,d0
        rts

;------------------------------------------------------------------------------
; devices_show_unit
; Input: A2 driver, D5.W unit, A6 state. Output: counted PROBE_PATH and
; updated footer. Modifies D0-D3, A0-A1 and CCR. Preserve any pending
; settings error for the final redraw after discovery.
;------------------------------------------------------------------------------
devices_show_unit:
        lea     PROBE_PATH(a6),a1
        bsr     devices_make_name
        move.b  STATUS_KIND(a6),-(sp)
        move.b  #STATUS_CHECK,STATUS_KIND(a6)
        bsr     window_progress
        move.b  (sp)+,STATUS_KIND(a6)
        rts

;------------------------------------------------------------------------------
; devices_step
; Input: A6 state with an active scan. Output: advances discovery or commits
; all rows. Modifies D0-D3, A0-A1 and CCR. The event loop yields between
; direct unit probes. An offline transport skips further units on its driver.
;------------------------------------------------------------------------------
devices_step:
        movem.l d4-d6/a2,-(sp)
.next_driver:
        moveq   #0,d4
        move.w  SCAN_DRIVER(a6),d4
        cmp.w   SCAN_DRIVERS+VEC_COUNT(a6),d4
        beq     .aliases
        mulu    #DRV_SIZE,d4
        movea.l SCAN_DRIVERS+VEC_DATA(a6),a2
        adda.l  d4,a2
        cmpi.w  #1,SCAN_UNIT(a6)
        bne.s   .unit
        cmpi.b  #DRV_EXCLUDED,DRV_KIND(a2)
        beq.s   .skip_driver
        bsr     devices_skipped
        tst.w   d0
        beq.s   .classify
.skip_driver:
        addq.w  #1,SCAN_DRIVER(a6)
        bra.s   .next_driver
.classify:
        cmpi.b  #DRV_ALIAS,DRV_KIND(a2)
        bne.s   .unit
        addq.w  #1,SCAN_DRIVER(a6)
        move.w  SCAN_DRIVER(a6),SCAN_ALIAS(a6)
        bra.s   .next_driver
.unit:
        move.w  SCAN_UNIT(a6),d5
        bsr     devices_show_unit
        cmpi.b  #DRV_RAM,DRV_KIND(a2)
        bne.s   .probe
        move.w  d5,d0
        subq.w  #1,d0
        btst    d0,DRV_UNITS(a2)
        beq.s   .advance
        bra.s   .available
.probe:
        lea     PROBE_PATH(a6),a0
        bsr     devices_probe
        tst.l   d0
        beq.s   .available
        tst.b   PROBE_OPEN(a6)
        bne     .failed
        cmpi.l  #ERR_TRNS,d0
        beq.s   .offline
        cmpi.l  #ERR_NC,d0
        bne.s   .advance                       ; includes -7, an absent unit
.offline:
        move.w  #DEVICE_UNITS,SCAN_UNIT(a6)
        bra.s   .advance
.available:
        moveq   #0,d6
        bsr     devices_add
.advance:
        addq.w  #1,SCAN_UNIT(a6)
        cmpi.w  #DEVICE_UNITS,SCAN_UNIT(a6)
        bls.s   .done
        move.w  #1,SCAN_UNIT(a6)
        addq.w  #1,SCAN_DRIVER(a6)
        bra.s   .done
.aliases:
        moveq   #0,d4
        move.w  SCAN_ALIAS(a6),d4
        beq.s   .complete
        subq.w  #1,d4
        mulu    #DRV_SIZE,d4
        movea.l SCAN_DRIVERS+VEC_DATA(a6),a2
        adda.l  d4,a2
        moveq   #0,d5
        move.w  SCAN_UNIT(a6),d5
        bsr     devices_show_unit
        bsr     devices_alias_target
        tst.l   d0
        bne.s   .next_alias
        move.w  d5,d6
        bsr     devices_add
        move.w  d5,d0
        subq.w  #1,d0
        mulu    #PATH_SIZE,d0
        lea     NEXT_ALIAS_PATHS(a6),a1
        adda.l  d0,a1
        lea     PROBE_PATH(a6),a0
        move.w  (a0),d0
        addq.w  #2,d0
        bsr     bytes_copy
.next_alias:
        tst.b   PROBE_OPEN(a6)
        bne.s   .failed
        addq.w  #1,SCAN_UNIT(a6)
        cmpi.w  #DEVICE_UNITS,SCAN_UNIT(a6)
        bls.s   .done
.complete:
        bsr     devices_commit
        bra.s   .done
.failed:
        bsr     devices_error
.done:
        movem.l (sp)+,d4-d6/a2
        rts

;------------------------------------------------------------------------------
; devices_probe / devices_close_probe
; Input: A0 counted directory path for open, A6 state.
; Output: D0.L open or close status. Modifies D0-D3, A0-A1 and CCR. A failed
; close leaves the channel tracked so exit can retry it.
;------------------------------------------------------------------------------
devices_probe:
        moveq   #JOB_CURRENT,d1
        moveq   #OPEN_DIR,d3
        moveq   #IOA_OPEN,d0
        trap    #2
        tst.l   d0
        beq.s   .opened
        rts
.opened:
        st      PROBE_OPEN(a6)
        move.l  a0,PROBE_CHANNEL(a6)
devices_close_probe:
        moveq   #0,d0
        tst.b   PROBE_OPEN(a6)
        beq.s   .done
        movea.l PROBE_CHANNEL(a6),a0
        moveq   #IOA_CLOS,d0
        trap    #2
        tst.l   d0
        bne.s   .done
        clr.b   PROBE_OPEN(a6)
.done:
        rts

;------------------------------------------------------------------------------
; devices_alias_target
; Input: D5.W DEV unit, A6 state. Output: D0.L zero with a verified target
; in PROBE_PATH, or a QDOS error. Modifies D0-D3, A0-A1 and CCR.
; Uses DEV's USE$/NEXT extensions to follow configured fallback slots. Only
; direct units already verified in this scan can be opened through a mapping.
;------------------------------------------------------------------------------
devices_alias_target:
        movem.l d4-d7/a2-a3,-(sp)
        moveq   #0,d4                           ; visited DEV slots
        moveq   #0,d6
        move.w  d5,d6
.target:
        bset    d6,d4
        bne     .absent
        lea     PROBE_PATH(a6),a1
        move.l  #'USE$',d2
        move.w  #TH_RETURN_STR,d3
        bsr     devices_alias_setting
        tst.l   d0
        bne     .absent
        lea     PROBE_PATH(a6),a0
        moveq   #0,d7
        move.w  (a0),d7
        cmpi.w  #3,d7
        blo.s   .fallback
        cmpi.w  #PATH_MAX-1,d7
        bhi.s   .fallback

        ; Derive the physical device prefix once, then match a verified row.
        moveq   #2,d3
.prefix:
        addq.w  #1,d3
        cmp.w   d7,d3
        bhi.s   .fallback
        cmpi.b  #'_',1(a0,d3.w)
        beq.s   .find
        cmpi.w  #DEVICE_NAME_MAX+2,d3
        blo.s   .prefix
        bra.s   .fallback
.find:
        move.w  d3,-(sp)                        ; physical prefix length
        move.w  d3,d0
        lea     2(a0),a1
        lea     NEXT_DEVICES(a6),a2
        bsr     devices_find
        move.w  (sp)+,d3
        move.l  a0,d0
        beq.s   .fallback
        cmp.w   d3,d7
        beq.s   .ready                          ; root was verified already
        lea     PROBE_PATH(a6),a0
        cmpi.b  #'_',1(a0,d7.w)
        beq.s   .check_directory
        move.b  #'_',2(a0,d7.w)
        addq.w  #1,(a0)
.check_directory:
        moveq   #0,d0
        move.w  d3,d0
        bsr     directory_check_path
        tst.l   d0
        bne.s   .fallback
        lea     PROBE_PATH(a6),a0
        bsr     devices_probe
        tst.l   d0
        beq.s   .done
        tst.b   PROBE_OPEN(a6)
        bne.s   .done
.fallback:
        clr.w   -(sp)
        movea.l sp,a1
        move.l  #'NEXT',d2
        move.w  #TH_RETURN_BYTE,d3
        bsr     devices_alias_setting
        moveq   #0,d6
        move.b  (sp),d6
        addq.l  #2,sp
        tst.l   d0
        bne     .absent
        subq.w  #1,d6
        cmpi.w  #DEVICE_UNITS,d6
        bhs.s   .absent
        addq.w  #1,d6
        bra     .target
.absent:
        moveq   #ERR_FDNF,d0
        bra.s   .done
.ready:
        moveq   #0,d0
.done:
        movem.l (sp)+,d4-d7/a2-a3
        rts

;------------------------------------------------------------------------------
; devices_alias_setting
; Input: D2.L DEV extension, D3.W return parameter type, D6.L unit, A1
; result storage. Output: D0.L status. Modifies D0-D3, A0-A1 and CCR.
; Uses and releases the DEV Thing for this call only. It opens no channel.
;------------------------------------------------------------------------------
devices_alias_setting:
        movem.l a2-a3,-(sp)
        move.l  a1,-(sp)
        andi.l  #$ffff,d3
        move.l  d3,-(sp)
        move.l  d6,-(sp)
        lea     dev_thing_name(pc),a0
        moveq   #JOB_CURRENT,d1
        moveq   #0,d3
        moveq   #SMS_UTHG,d0
        bsr     thing_call
        tst.l   d0
        bne.s   .done
        movea.l a1,a3
        movea.l sp,a1
        jsr     TH_CODE(a3)
        move.l  d0,-(sp)
        lea     dev_thing_name(pc),a0
        moveq   #JOB_CURRENT,d1
        moveq   #SMS_FTHG,d0
        bsr     thing_call
        move.l  (sp)+,d0
.done:
        lea     12(sp),sp
        movem.l (sp)+,a2-a3
        rts

;------------------------------------------------------------------------------
; devices_find
; Input: D0.W length, A1 uppercase path prefix, A2 row vector.
; Output: A0 matching direct device or zero. Modifies D0-D3, A0 and CCR.
; The alias table uses the uppercase spelling returned by DEV USE$.
;------------------------------------------------------------------------------
devices_find:
        move.w  VEC_COUNT(a2),d2
        beq.s   .absent
        movea.l VEC_DATA(a2),a0
.next:
        cmp.w   (a0),d0
        bne.s   .advance
        tst.w   DEV_ALIAS(a0)
        bne.s   .advance
        moveq   #0,d1
.match:
        move.b  (a1,d1.w),d3
        cmp.b   2(a0,d1.w),d3
        bne.s   .advance
        addq.w  #1,d1
        cmp.w   d0,d1
        blo.s   .match
        rts
.advance:
        adda.w  #DEV_SIZE,a0
        subq.w  #1,d2
        bne.s   .next
.absent:
        suba.l  a0,a0
        rts

;------------------------------------------------------------------------------
; devices_add / devices_make_name
; Input: A2 driver entry, D5.W unit. For add, D6.W alias slot (or zero),
; A6 state. For make_name, A1 output buffer of at least eight bytes.
; Output: appended row or counted name. Modifies D0-D1, A0-A1 and CCR.
;------------------------------------------------------------------------------
devices_add:
        move.w  NEXT_DEVICES+VEC_COUNT(a6),d0
        mulu    #DEV_SIZE,d0
        movea.l NEXT_DEVICES+VEC_DATA(a6),a1
        adda.l  d0,a1
        move.w  d6,DEV_ALIAS(a1)
        addq.w  #1,NEXT_DEVICES+VEC_COUNT(a6)
devices_make_name:
        move.w  DRV_LENGTH(a2),d0
        addq.w  #2,d0
        move.w  d0,(a1)+
        subq.w  #2,d0
        lea     DRV_NAME(a2),a0
        bsr     bytes_copy
        move.w  d5,d0
        addi.b  #'0',d0
        move.b  d0,(a1)+
        move.b  #'_',(a1)
        rts

;------------------------------------------------------------------------------
; devices_commit / devices_error / devices_release_scan
; Input: A6 state. For error, D0.L error to show and return.
; Modifies D0-D3, A0-A1 and CCR. Commit releases the old visible vector.
; Error releases staging and leaves the visible vector and listing intact.
;------------------------------------------------------------------------------
devices_commit:
        move.l  a2,-(sp)
        lea     DEVICES(a6),a2
        bsr     vector_free
        move.l  NEXT_DEVICES+VEC_DATA(a6),DEVICES+VEC_DATA(a6)
        move.l  NEXT_DEVICES+VEC_COUNT(a6),DEVICES+VEC_COUNT(a6)
        clr.l   NEXT_DEVICES+VEC_DATA(a6)
        clr.l   NEXT_DEVICES+VEC_COUNT(a6)
        lea     NEXT_ALIAS_PATHS(a6),a0
        lea     ALIAS_PATHS(a6),a1
        move.w  #DEVICE_UNITS*PATH_SIZE,d0
        bsr     bytes_copy
        clr.w   DEVICE_FIRST(a6)
        bsr     sidebar_recount_devices
        cmpi.b  #STATUS_SCAN_ERR,STATUS_KIND(a6)
        bne.s   .repaint
        clr.b   STATUS_KIND(a6)
.repaint:
        ; Discovery pauses during popups and drags. Keep any pending full
        ; repaint, including a retry if the console was locked.
        bset    #DRAW_DEVICES_BIT,DRAW_PENDING(a6)
        movea.l (sp)+,a2
        bra.s   devices_release_scan

devices_error:
        move.l  d0,-(sp)
        move.l  d0,STATUS_CODE(a6)
        move.b  #STATUS_SCAN_ERR,STATUS_KIND(a6)
        bset    #DRAW_DEVICES_BIT,DRAW_PENDING(a6)
        bsr.s   devices_release_scan
        move.l  (sp)+,d0
        rts

devices_release_scan:
        move.l  a2,-(sp)
        lea     NEXT_DEVICES(a6),a2
        bsr     vector_free
        lea     SCAN_DRIVERS(a6),a2
        bsr     vector_free
        movea.l (sp)+,a2
        rts

;------------------------------------------------------------------------------
; device_at
; Input: D0.W valid visible-table index, A6 state. Output: A0 device row.
; Modifies D0.L, A0 and CCR. The caller checks the index against VEC_COUNT.
;------------------------------------------------------------------------------
device_at:
        mulu    #DEV_SIZE,d0
        movea.l DEVICES+VEC_DATA(a6),a0
        adda.l  d0,a0
        rts

dev_thing_name:
        dc.w    3
        dc.b    'DEV'
        even
