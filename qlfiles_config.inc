;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_config.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Owns shared configuration I/O and serializes read-modify-write edits.
;==============================================================================

SMS_SSJB        equ     $08                     ; suspend the current job
; Allow 19,200 bytes for original settings and 26 for spaceUnit.
; Each rule needs at most 247 bytes
; (37 key, two 42-byte paths, two 63-byte templates) escaped up to sixfold,
; plus 128 bytes for the default action, keys and punctuation.
; Allow six bytes per path and argument byte plus keys and punctuation.
CONFIG_CAP      equ     19200+26+RULE_MAX*1610+PARAM_SLOTS*((PATH_MAX+PARAM_MAX)*6+64)
CONFIG_CHUNK    equ     16384                   ; positive word for I/O and ADDA.W
HOME_RET_STR    equ     $a100                   ; HOME Thing caller-sized string result
CONFIG_TRIES    equ     25                      ; one tick per busy retry
CONFIG_DIR_LEN  equ     3                       ; 'qf_' including the directory underscore
CONFIG_FILE_LEN equ     4                       ; settings and clipboard leaves, including locks

CONFIG_FAVORITE_ADD equ  10
CONFIG_FAVORITE_RENAME equ 11
CONFIG_FAVORITE_REMOVE equ 12
CONFIG_FAVORITE_UP equ   13
CONFIG_FAVORITE_DOWN equ 14
CONFIG_DEVICE_HIDE equ  15
CONFIG_DEVICE_SHOW equ  16
CONFIG_RULE_SAVE equ    17
CONFIG_RULE_DELETE equ  18
CONFIG_PARAMS   equ     19
CONFIG_SPACE    equ     20

;------------------------------------------------------------------------------
; exec_command
; Input: A6 state below the original EXEC stack. Output: A0 first command
; byte after the channel IDs and length, A1 end, D1.L byte count.
; Modifies D0 and CCR. The job owns the stack for its lifetime.
;------------------------------------------------------------------------------
exec_command:
        lea     APP_STATE(a6),a0
        moveq   #0,d0
        move.w  (a0)+,d0
        lsl.l   #2,d0
        adda.l  d0,a0
        moveq   #0,d1
        move.w  (a0)+,d1
        lea     (a0,d1.l),a1
        rts

;------------------------------------------------------------------------------
; exec_option / exec_find_option
; Input: A6 state, D3.B uppercase option letter. Find takes the command
; range from exec_command. Output: A0..A1 value without surrounding spaces,
; D1.L length or -1 if absent. Modifies D0-D2, A0-A1 and CCR.
; SMSQ/E retains its single leading -s and the whole comma-separated list.
; QDOS accepts -h, -s and -j in any order. Spaces inside a path are literal
; unless followed by a separate option. Never scan a binary Ctrl+N command.
;------------------------------------------------------------------------------
exec_option:
        bsr.s   exec_command
exec_find_option:
        bsr     exec_spaces
        cmpa.l  a1,a0
        bhs     .absent
        cmpi.b  #'-',(a0)+
        bne     .absent
        cmpa.l  a1,a0
        bhs     .absent
        move.b  (a0)+,d2
        andi.b  #$df,d2
        cmpa.l  a1,a0
        beq.s   .end
        cmpi.b  #' ',(a0)
        bne     .absent
        tst.b   QDOS_HOST(a6)
        beq.s   .end
        move.l  a0,d0
.scan:
        cmpi.b  #' ',(a0)+
        bne.s   .next
        cmpa.l  a1,a0
        bhs.s   .last
        cmpi.b  #'-',(a0)
        bne.s   .scan
        ; A hyphen in the directory name only starts another option
        ; when the complete word is -h, -j or -s.
        move.l  a1,d1
        sub.l   a0,d1
        cmpi.l  #2,d1
        blo.s   .last
        beq.s   .letter
        cmpi.b  #' ',2(a0)
        bne.s   .scan
.letter:
        move.b  1(a0),d1
        andi.b  #$df,d1
        cmpi.b  #'H',d1
        beq.s   .boundary
        cmpi.b  #'J',d1
        beq.s   .boundary
        cmpi.b  #'S',d1
        bne.s   .scan
.boundary:
        cmp.b   d3,d2
        bne.s   exec_find_option
        movea.l a0,a1
        bra.s   .last
.next:
        cmpa.l  a1,a0
        blo.s   .scan
.last:
        movea.l d0,a0
.end:
        cmp.b   d3,d2
        bne.s   .absent
        bsr     exec_spaces
.trim:
        cmpa.l  a1,a0
        bhs.s   .length
        cmpi.b  #' ',-1(a1)
        bne.s   .length
        subq.l  #1,a1
        bra.s   .trim
.length:
        move.l  a1,d1
        sub.l   a0,d1
        rts
.absent:
        moveq   #-1,d1
        rts

;------------------------------------------------------------------------------
; exec_spaces
; Input: A0..A1 byte range. Output: A0 first non-space or end.
; Modifies A0 and CCR. No storage changes.
;------------------------------------------------------------------------------
exec_spaces:
        cmpa.l  a1,a0
        bhs.s   .done
        cmpi.b  #' ',(a0)
        bne.s   .done
        addq.l  #1,a0
        bra.s   exec_spaces
.done:
        rts

;------------------------------------------------------------------------------
; instance_tag
; Input: A6 state. Output: D0.L private command tag, CCR modified.
; Keep the original command layout and length for both kinds of child.
;------------------------------------------------------------------------------
instance_tag:
        move.l  #INSTANCE_TAG,d0
        tst.b   JOYSTICK(a6)
        beq.s   .done
        move.l  #INSTANCE_JOY,d0
.done:
        rts

;------------------------------------------------------------------------------
; config_locate
; Input: A6 zeroed job state. Output: derives CONFIG_DIRECTORY from the
; QDOS override or registered launch directory and sets JOYSTICK for -j.
; Leaves the directory empty if unavailable or too long. Modifies D0-D3,
; A0-A1 and CCR. Called once at startup before reading preferences.
;------------------------------------------------------------------------------
config_locate:
        tst.b   QDOS_HOST(a6)
        beq.s   .registered
        bsr     exec_command
        cmpi.l  #INSTANCE_LEN,d1
        blo.s   .option
        tst.w   APP_STATE(a6)
        bne.s   .option
        cmpi.l  #INSTANCE_TAG,(a0)
        beq.s   .child
        cmpi.l  #INSTANCE_JOY,(a0)
        bne.s   .option
        st      JOYSTICK(a6)
.child:
        ; Without an explicit directory the child still uses HOME.
        cmpi.l  #INSTANCE_LEN,d1
        beq.s   .registered
        lea     INSTANCE_LEN(a0),a0
        subi.l  #INSTANCE_LEN,d1
        bra.s   .copy
.option:
        moveq   #'J',d3
        bsr     exec_find_option
        tst.l   d1                              ; only a standalone flag has length zero
        seq     JOYSTICK(a6)
        moveq   #'H',d3
        bsr     exec_option
        tst.l   d1
        bmi.s   .registered
.copy:
        ; An invalid explicit path must not redirect Ctrl+N to HOME.
        st      HOME_OVERRIDE(a6)
        tst.l   d1
        beq.s   .bad_location
        cmpi.l  #PATH_MAX,d1
        bhi.s   .bad_location
        lea     CONFIG_DIRECTORY(a6),a1
        move.w  d1,(a1)+
        move.w  d1,d0
        bsr     bytes_copy
        bra.s   .validate
.registered:
        lea     CONFIG_DIRECTORY(a6),a1
        bsr     config_home
        tst.l   d0
        bne.s   .bad_location
.validate:
        lea     CONFIG_DIRECTORY(a6),a0
        bsr     navigation_prefix
        tst.w   d0
        beq.s   .bad_location
        move.w  (a0),d1
        move.w  d1,d2
        sub.w   d0,d2
        cmpi.w  #NAME_MAX-CONFIG_DIR_LEN-CONFIG_FILE_LEN,d2
        bhi.s   .bad_location
        lea     2(a0,d1.w),a1
        cmpi.b  #'_',-1(a1)
        beq.s   .suffix
        cmpi.w  #NAME_MAX-CONFIG_DIR_LEN-CONFIG_FILE_LEN,d2
        bhs.s   .bad_location
        move.b  #'_',(a1)+
        addq.w  #1,(a0)
.suffix:
        tst.b   HOME_OVERRIDE(a6)
        beq.s   .append
        move.b  1(a0),HOME_OVERRIDE(a6)
.append:
        addi.w  #CONFIG_DIR_LEN,(a0)
        lea     config_directory_suffix(pc),a0
        moveq   #CONFIG_DIR_LEN,d0
        bra     bytes_copy
.bad_location:
        clr.w   CONFIG_DIRECTORY(a6)
        rts

;------------------------------------------------------------------------------
; config_home / config_home_file
; Input: A1 PATH_SIZE-byte result buffer. Output: D0.L status and counted
; launch directory (GETH) or full executable name (GETF) on success.
; Modifies D0-D3, A0-A1 and CCR. Release the HOME Thing after either call.
;------------------------------------------------------------------------------
config_home:
        move.l  #'GETH',d2
        bra.s   config_home_query
config_home_file:
        move.l  #'GETF',d2
; Common entry with D2.L HOME extension ID and the same buffer contract.
config_home_query:
        move.l  a2,-(sp)
        move.l  a1,-(sp)
        move.w  #PATH_SIZE,-(sp)
        move.w  #HOME_RET_STR,-(sp)
        move.l  #JOB_CURRENT,-(sp)
        lea     config_home_name(pc),a0
        moveq   #JOB_CURRENT,d1
        moveq   #0,d3
        moveq   #SMS_UTHG,d0
        bsr     thing_call
        tst.l   d0
        bne.s   .done
        movea.l a1,a0
        movea.l sp,a1
        jsr     TH_CODE(a0)
        move.l  d0,-(sp)
        lea     config_home_name(pc),a0
        moveq   #JOB_CURRENT,d1
        moveq   #SMS_FTHG,d0
        bsr     thing_call
        move.l  (sp)+,d0
.done:
        lea     12(sp),sp
        movea.l (sp)+,a2
        rts

;------------------------------------------------------------------------------
; config_start
; Input: A6 zeroed job state. Output: D0.L status. Locates the settings
; folder, creates it when absent, and loads or creates cfg. Modifies
; D0-D3, A0-A1 and CCR. Creation takes the same exclusive lock as edits
; so a second instance cannot replace an existing file with defaults.
;------------------------------------------------------------------------------
config_start:
        movem.l a2-a3,-(sp)
        bsr     config_locate
        bsr     config_directory_open
        tst.l   d0
        bne.s   .fallback
        bsr     config_lock_take
        tst.l   d0
        bne.s   .fallback
        move.l  a0,CONFIG_LOCK(a6)
        bsr     config_allocate
        tst.l   d0
        bne.s   .unlock
        bsr     config_read
        tst.l   d0
        bne.s   .release
        tst.b   d1
        beq.s   .release
        bsr     config_publish
.release:
        bsr     config_release
.unlock:
        bsr     config_unlock
        ; Import independently, preserving the first startup error.
        move.l  d0,-(sp)
        bsr     clipboard_migrate
        tst.l   (sp)
        beq.s   .status
        move.l  (sp),d0
.status:
        addq.l  #4,sp
.done:
        movem.l (sp)+,a2-a3
        rts
.fallback:
        ; A read-only installation can still use its existing preferences.
        move.l  d0,-(sp)
        bsr     config_refresh
        move.l  (sp)+,d0
        bra.s   .done

;------------------------------------------------------------------------------
; config_refresh
; Input: A6 state. Output: D0.L status and settings read for Refresh.
; Modifies D0-D3, A0-A1 and CCR. Takes a shared lock if one exists so it
; cannot read halfway through publication.
;------------------------------------------------------------------------------
config_refresh:
        move.l  a3,-(sp)
        moveq   #0,d0
        bsr     config_unlock
        tst.l   d0
        bne.s   .done
        tst.w   CONFIG_DIRECTORY(a6)
        beq.s   .idle
        bsr     config_verify_directory
        cmpi.l  #ERR_FDNF,d0
        beq.s   .idle
        tst.l   d0
        bne.s   .done
        lea     config_lock_name(pc),a1
        moveq   #OPEN_SHARED,d3
        bsr     config_lock_open
        cmpi.l  #ERR_FDNF,d0
        beq.s   .read
        tst.l   d0
        bne.s   .done
        move.l  a0,CONFIG_LOCK(a6)
.read:
        bsr     config_allocate
        tst.l   d0
        bne.s   .unlock
        bsr     config_read
        bsr     config_release
.unlock:
        bsr     config_unlock
.done:
        movea.l (sp)+,a3
        rts
.idle:
        bsr     config_defaults
        moveq   #0,d0
        bra.s   .done

;------------------------------------------------------------------------------
; config_reload_devices
; Input: A6 state. Output: re-reads shared preferences and starts device
; discovery. Modifies D0-D3, A0-A1 and CCR. Runtime window geometry stays
; local while Favorites and hidden units reflect the shared file.
;------------------------------------------------------------------------------
config_reload_devices:
        bsr     config_refresh
        move.l  d0,-(sp)
        bsr     sidebar_layout
        bsr     sidebar_devices_changed
        bsr     devices_refresh
        move.l  (sp)+,d0
        bne     config_status
        ; With no open directory, F5 has no listing repaint to clear an
        ; earlier settings warning. Keep any independent discovery error.
        cmpi.b  #STATUS_PREF_ERR,STATUS_KIND(a6)
        bne.s   .done
        clr.b   STATUS_KIND(a6)
.done:
        rts

;------------------------------------------------------------------------------
; config_update
; Input: D0.B preference operation, A6 state. Output: D0.L status.
; Modifies D0-D3, A0-A1 and CCR. The persistent exclusive lock is independent
; of the files being renamed, so all instances read and modify one generation
; at a time. Re-reads under lock and modifies only the requested preference.
;------------------------------------------------------------------------------
config_update:
        movem.l d4/a3,-(sp)
        move.b  d0,CONFIG_UPDATE(a6)
        moveq   #0,d0
        bsr     config_unlock
        tst.l   d0
        bne     .report
        bsr     config_directory_open
        tst.l   d0
        bne.s   .report
        bsr     config_lock_take
        tst.l   d0
        bne.s   .report
        move.l  a0,CONFIG_LOCK(a6)
        bsr     config_allocate
        tst.l   d0
        bne.s   .unlock
        bsr     config_read
        tst.l   d0
        bne.s   .release
        bsr.s   config_apply
        tst.l   d0
        bne.s   .release
        bsr     config_publish
        tst.l   d0
        beq.s   .release
        ; Restore the latest committed data before releasing the lock.
        move.l  d0,-(sp)
        bsr     config_read
        move.l  (sp)+,d0
.release:
        bsr     config_release
.unlock:
        bsr     config_unlock
.report:
        move.l  d0,d4
        bsr     sidebar_layout
        bsr     sidebar_devices_changed
        move.l  d4,d0
        bne.s   .error
        cmpi.b  #STATUS_PREF_ERR,STATUS_KIND(a6)
        bne.s   .reveal
        clr.b   STATUS_KIND(a6)
.reveal:
        cmpi.b  #CONFIG_FAVORITE_ADD,CONFIG_UPDATE(a6)
        bne.s   .success
        bsr     favorite_reveal
.success:
        moveq   #0,d0
        bra.s   .done
.error:
        bsr.s   config_status
.done:
        movem.l (sp)+,d4/a3
        rts

;------------------------------------------------------------------------------
; config_status
; Input: D0.L settings error, A6 state. Output: schedules error repaint,
; returns the same error. Modifies CCR.
;------------------------------------------------------------------------------
config_status:
        move.l  d0,STATUS_CODE(a6)
        move.b  #STATUS_PREF_ERR,STATUS_KIND(a6)
        st      DRAW_PENDING(a6)
        rts

;------------------------------------------------------------------------------
; config_apply
; Input: CONFIG_UPDATE and corresponding staged edit, A6 state loaded
; from disk. Output: D0.L status and updated preferences. Modifies
; D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
config_apply:
        move.b  CONFIG_UPDATE(a6),d0
        cmpi.b  #CONFIG_SPACE,d0
        bne.s   .parameters
        move.b  CONFIG_TARGET(a6),SPACE_UNIT(a6)
        bra.s   .done
.parameters:
        cmpi.b  #CONFIG_PARAMS,d0
        beq     parameters_apply
        cmpi.b  #CONFIG_RULE_SAVE,d0
        bhs     association_apply
        cmpi.b  #CONFIG_DEVICE_HIDE,d0
        bhs     sidebar_device_preference
        cmpi.b  #CONFIG_FAVORITE_ADD,d0
        bhs     favorite_edit
        cmpi.b  #DRAG_MOVE,d0
        beq.s   .move
        cmpi.b  #DRAG_SIZE,d0
        beq.s   .size
        move.w  SIDE_WIDTH(a6),PREF_SIDE(a6)
        bra.s   .done
.move:
        move.l  WIN_RECT+RECT_X(a6),PREF_RECT+RECT_X(a6)
        move.b  #3,PREF_ORIGIN(a6)
        bra.s   .done
.size:
        move.l  WIN_RECT(a6),PREF_RECT(a6)
.done:
        moveq   #0,d0
        rts

;------------------------------------------------------------------------------
; config_directory_open
; Input: A6 configured directory. Output: D0.L status. Modifies D0-D3,
; A0-A1 and CCR. Verifies that the prefix names a genuine directory. Creates
; it with the same ownership as New Folder.
; A concurrent creator may win, in which case recheck the newly made folder.
;------------------------------------------------------------------------------
config_directory_open:
        bsr.s   config_verify_directory
        cmpi.l  #ERR_FDNF,d0
        bne.s   .done
        bsr     config_check_parent
        tst.l   d0
        bne.s   .done
        lea     CONFIG_DIRECTORY(a6),a0
        lea     ACTION_PATH(a6),a1
        move.w  (a0)+,d0
        subq.w  #1,d0
        move.w  d0,(a1)+
        bsr     bytes_copy
        bsr     action_make_dir
        tst.l   d0
        beq.s   .done
        cmpi.l  #ERR_FEX,d0
        bne.s   .done
        bra.s   config_verify_directory
.done:
        rts

;------------------------------------------------------------------------------
; config_verify_directory
; Input: A6 state. Output: D0.L status for the dedicated directory. Modifies
; D0-D3, A0-A1 and CCR. A blank location cannot be used for settings writes.
;------------------------------------------------------------------------------
config_verify_directory:
        lea     CONFIG_DIRECTORY(a6),a0
        bsr     navigation_prefix
        tst.w   d0
        bne     directory_check_path
        moveq   #ERR_INAM,d0
        rts

;------------------------------------------------------------------------------
; config_check_parent
; Input: A6 state, CONFIG_DIRECTORY valid for the missing settings folder.
; Output: D0.L status. Modifies D0-D3, A0-A1 and CCR. Verify the launch
; directory and reject sibling files that MAKE_DIR would move under
; the new settings directory. Restores navigation staging on every path.
;------------------------------------------------------------------------------
config_check_parent:
        ; Only NEXT_ROOT changes. A byte push on A7 keeps the stack even.
        move.b  NEXT_ROOT(a6),-(sp)
        lea     -PATH_SIZE(sp),sp
        lea     NEXT_PATH(a6),a0
        movea.l sp,a1
        moveq   #PATH_SIZE,d0
        bsr     bytes_copy
        lea     CONFIG_DIRECTORY(a6),a0
        lea     NEXT_PATH(a6),a1
        move.w  (a0)+,d0
        subi.w  #CONFIG_DIR_LEN,d0
        move.w  d0,(a1)+
        bsr     bytes_copy
        lea     NEXT_PATH(a6),a0
        bsr     navigation_prefix
        move.b  d0,NEXT_ROOT(a6)
        bsr     directory_check_path
        tst.l   d0
        bne.s   .restore
        move.b  #SCAN_CFG_PREFIX,DIRECTORY_MODE(a6)
        bsr     directory_scan
        clr.b   DIRECTORY_MODE(a6)
.restore:
        move.l  d0,d3
        movea.l sp,a0
        lea     NEXT_PATH(a6),a1
        moveq   #PATH_SIZE,d0
        bsr     bytes_copy
        lea     PATH_SIZE(sp),sp
        move.b  (sp)+,NEXT_ROOT(a6)
        move.l  d3,d0
        rts

;------------------------------------------------------------------------------
; config_lock_take / config_lock_open
; Input: A6 state. Open also takes A1 counted file leaf and D3 open mode.
; Output: D0.L status, A0 owned channel on success. Modifies D0-D3, A0-A1,
; CCR. The persistent file remains in place after release. A competing job
; can create it first, so retry an exclusive open after a create collision.
;------------------------------------------------------------------------------
config_lock_take:
        lea     config_lock_name(pc),a1

;------------------------------------------------------------------------------
; config_lock_named
; Input: A1 counted lock filename, A6 state. Output: owned exclusive lock
; channel in A0 on success. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
config_lock_named:
        move.l  a1,-(sp)
        moveq   #OPEN_EXCLUSIVE,d3
        bsr.s   config_lock_open
        cmpi.l  #ERR_FDNF,d0
        bne.s   .done
        lea     CONFIG_PATH(a6),a0
        moveq   #OPEN_NEW,d3
        bsr     config_open
        cmpi.l  #ERR_FEX,d0
        bne.s   .done
        movea.l (sp)+,a1
        moveq   #OPEN_EXCLUSIVE,d3
        bra.s   config_lock_open
.done:
        addq.l  #4,sp
        rts

config_lock_open:
        movem.l d4-d5,-(sp)
        move.w  d3,d5
        lea     CONFIG_PATH(a6),a0
        bsr     config_filename
        moveq   #CONFIG_TRIES-1,d4
.retry:
        lea     CONFIG_PATH(a6),a0
        move.w  d5,d3
        bsr     config_open
        cmpi.l  #ERR_FDIU,d0
        bne.s   .done
        tst.w   d4
        beq.s   .done
        moveq   #SMS_SSJB,d0
        moveq   #JOB_CURRENT,d1
        moveq   #1,d3
        suba.l  a1,a1
        trap    #1
        dbra    d4,.retry
.done:
        movem.l (sp)+,d4-d5
        rts

;------------------------------------------------------------------------------
; config_unlock / config_allocate / config_release
; Input: A6 state. Unlock and release also take D0.L prior result. Allocate
; owns a CONFIG_CAP-byte common-heap buffer in A3 on success. Release frees
; it, and unlock closes the job-owned lock channel. Both retain the first
; error. Modifies D0-D3, A0-A1 and CCR; allocate/release also modify A3.
;------------------------------------------------------------------------------
config_unlock:
        move.l  CONFIG_LOCK(a6),d1
        beq.s   .done
        move.l  d0,-(sp)
        movea.l d1,a0
        moveq   #IOA_CLOS,d0
        trap    #2
        tst.l   d0
        bne.s   .status
        clr.l   CONFIG_LOCK(a6)
.status:
        tst.l   (sp)
        beq.s   .prior_ok
        move.l  (sp),d0
.prior_ok:
        addq.l  #4,sp
.done:
        rts
config_allocate:
        move.l  #CONFIG_CAP,d1
        bsr     heap_allocate
        movea.l a0,a3
        rts
config_release:
        move.l  d0,-(sp)
        movea.l a3,a0
        bsr     heap_release
        suba.l  a3,a3
        tst.l   (sp)
        beq.s   .free_status
        move.l  (sp),d0
.free_status:
        addq.l  #4,sp
        rts

;------------------------------------------------------------------------------
; config_read
; Input: A3 owned JSON buffer, A6 state, shared or exclusive lock if present.
; Output: D0.L status and D1.B nonzero if the primary is absent. Load the
; previous generation only if publication left the primary missing. A bad
; document gives the browser clean defaults but fails the transaction, so
; neither startup nor an edit can publish defaults over recoverable data.
; Preserves existing state on an I/O failure.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
config_read:
        lea     config_main_name(pc),a1
        bsr     config_read_file
        cmpi.l  #ERR_FDNF,d0
        bne.s   .decode
        lea     config_old_name(pc),a1
        bsr     config_read_file
        cmpi.l  #ERR_FDNF,d0
        bne.s   .recover
        ; Only absent short generations permit importing old settings.
        ; Startup publishes the decoded data under the normal write lock.
        lea     config_legacy_main(pc),a1
        lea     config_legacy_old(pc),a0
        bsr     config_legacy_open
        cmpi.l  #ERR_FDNF,d0
        beq.s   .missing
        tst.l   d0
        bne.s   .recover
        bsr     config_read_channel
.recover:
        bsr.s   .decode
        moveq   #1,d1
        rts
.decode:
        tst.l   d0
        bne.s   .done
        bsr.s   config_defaults
        movea.l a3,a0
        bsr     json_decode
        tst.l   d0
        beq.s   .done
        bsr.s   config_defaults
        move.l  #CONFIG_INVALID,d0
.done:
        moveq   #0,d1
        rts
.missing:
        bsr.s   config_defaults
        moveq   #0,d0
        moveq   #1,d1
        rts

;------------------------------------------------------------------------------
; config_defaults
; Input: A6 state. Output: clears persistent fields without changing live
; geometry. Preserves registers, modifies CCR.
;------------------------------------------------------------------------------
config_defaults:
        clr.w   PARAM_COUNT(a6)
        clr.w   RULE_COUNT(a6)
        clr.w   FAVORITE_COUNT(a6)
        clr.w   HIDDEN_COUNT(a6)
        clr.l   PREF_RECT(a6)
        clr.l   PREF_RECT+RECT_X(a6)
        clr.w   PREF_SIDE(a6)
        clr.b   PREF_ORIGIN(a6)
        clr.b   SPACE_UNIT(a6)                 ; older files default to sectors
        rts

;------------------------------------------------------------------------------
; config_read_file
; Input: A1 counted file leaf, A3 owned JSON buffer, A6 state. Output:
; D0.L status, A1 exclusive end on success. Modifies D0-D3, A0-A1 and CCR.
; Owns the shared file channel until the read or error path closes it.
;------------------------------------------------------------------------------
config_read_file:
        bsr     config_open_shared
        tst.l   d0
        beq.s   config_read_channel
        rts

;------------------------------------------------------------------------------
; config_read_channel
; Input: A0 owned settings channel, A3 JSON buffer. Same output and register
; usage as config_read_file. Closes the channel on every return.
;------------------------------------------------------------------------------
config_read_channel:
        movem.l d4-d5/a4-a5,-(sp)
        movea.l a0,a5
        movea.l a3,a4
        move.w  #CONFIG_CAP,d4
.read:
        movea.l a5,a0
        movea.l a4,a1
        bsr     config_chunk
        moveq   #0,d1
        moveq   #IOB_FMUL,d0
        bsr     action_io
        move.l  d0,d5
        cmp.w   d2,d1
        bhi.s   .bad_count
        adda.w  d1,a4
        sub.w   d1,d4
        cmpi.l  #ERR_EOF,d5
        beq.s   .eof
        tst.l   d5
        beq.s   .progress
        cmpi.l  #ERR_NC,d5
        bne.s   .close
        tst.w   d1
        beq.s   .close
.progress:
        tst.w   d1
        beq.s   .bad_count
        tst.w   d4
        bne.s   .read
        move.l  #CONFIG_INVALID,d5             ; file exceeds the JSON buffer
        bra.s   .close
.bad_count:
        moveq   #ERR_FERR,d5
        bra.s   .close
.eof:
        moveq   #0,d5
.close:
        movea.l a5,a0
        move.l  d5,d0
        bsr     action_close
        movea.l a4,a1
        movem.l (sp)+,d4-d5/a4-a5
        rts

;------------------------------------------------------------------------------
; config_publish / config_write_temp
; Input: A3 owned JSON buffer, A6 preferences under the exclusive lock.
; Output: D0.L status. Modifies D0-D3, A0-A1 and CCR. Write and close the
; temporary file before replacing anything. Retain the old generation
; until the new one has been renamed successfully, including on errors.
;------------------------------------------------------------------------------
config_publish:
        lea     config_new_name(pc),a1
        bsr     config_delete
        tst.l   d0
        bne.s   .done
        bsr.s   config_write_temp
        tst.l   d0
        bne.s   .cleanup
        bsr     config_backup
        tst.l   d0
        bne.s   .cleanup
        lea     config_new_name(pc),a1
        lea     CONFIG_PATH(a6),a0
        bsr     config_filename
        lea     config_main_name(pc),a1
        bsr     config_rename
        tst.l   d0
        bne.s   .cleanup
        lea     config_old_name(pc),a1
        bsr     config_delete
        moveq   #0,d0                          ; the published generation is authoritative
.done:
        rts
.cleanup:
        move.l  d0,-(sp)
        lea     config_new_name(pc),a1
        bsr     config_delete
        move.l  (sp)+,d0
        rts

config_write_temp:
        movem.l d4-d5/a4-a5,-(sp)
        movea.l a3,a0
        bsr     json_encode
        suba.l  a3,a0
        move.w  a0,d4
        lea     config_new_name(pc),a1
        lea     CONFIG_PATH(a6),a0
        bsr     config_filename
        moveq   #OPEN_NEW,d3
        bsr     config_open
        tst.l   d0
        bne.s   .done
        movea.l a0,a5
        movea.l a3,a4
.write:
        movea.l a5,a0
        movea.l a4,a1
        bsr.s   config_chunk
        moveq   #0,d1
        moveq   #IOB_SMUL,d0
        bsr     action_io
        move.l  d0,d5
        cmp.w   d2,d1
        bhi.s   .bad_count
        adda.w  d1,a4
        sub.w   d1,d4
        tst.l   d5
        beq.s   .progress
        cmpi.l  #ERR_NC,d5
        bne.s   .close
        tst.w   d1
        beq.s   .close
.progress:
        tst.w   d1
        beq.s   .bad_count
        tst.w   d4
        bne.s   .write
        moveq   #0,d5
        bra.s   .close
.bad_count:
        moveq   #ERR_FERR,d5
.close:
        movea.l a5,a0
        move.l  d5,d0
        bsr     action_close
.done:
        movem.l (sp)+,d4-d5/a4-a5
        rts

;------------------------------------------------------------------------------
; config_chunk
; Input: D4.W unsigned remaining buffer size. Output: D2.L transfer limit.
; Modifies D2 and CCR. Keep the byte count positive for signed word offsets.
;------------------------------------------------------------------------------
config_chunk:
        moveq   #0,d2
        move.w  d4,d2
        cmpi.w  #CONFIG_CHUNK,d2
        bls.s   .done
        move.w  #CONFIG_CHUNK,d2
.done:
        rts

;------------------------------------------------------------------------------
; config_backup
; Input: A6 state under the exclusive lock. Output: D0.L status. Modifies
; D0-D3, A0-A1 and CCR. Moves the primary to the backup name. If the primary
; is absent, leaves any existing recovery file in place.
;------------------------------------------------------------------------------
config_backup:
        lea     config_main_name(pc),a1
        lea     config_old_name(pc),a0

;------------------------------------------------------------------------------
; config_backup_file
; Input: A1 primary leaf, A0 backup leaf, A6 state under their exclusive
; lock. Output: D0.L status. Modifies D0-D3, A0-A1 and CCR. A missing
; primary leaves any existing backup intact.
;------------------------------------------------------------------------------
config_backup_file:
        movem.l a4-a5,-(sp)
        movea.l a0,a5
        lea     CONFIG_PATH(a6),a0
        bsr     config_filename
        moveq   #OPEN_EXCLUSIVE,d3
        bsr.s   config_open
        tst.l   d0
        beq.s   .previous
        cmpi.l  #ERR_FDNF,d0
        bne.s   .done
        moveq   #0,d0
        bra.s   .done
.previous:
        movea.l a0,a4
        movea.l a5,a1
        bsr.s   config_delete
        tst.l   d0
        bne.s   .close
        movea.l a5,a1
        bsr.s   config_rename_path
        movea.l a4,a0
        bsr.s   config_rename_open
.close:
        movea.l a4,a0
        bsr     action_close
.done:
        movem.l (sp)+,a4-a5
        rts

;------------------------------------------------------------------------------
; config_delete / config_rename / config_open
; Input: A6 state. Delete takes A1 counted file leaf, rename also uses
; the source CONFIG_PATH. Open takes A0 full filename, D3 open mode.
; Output: D0.L status, A0 channel for successful open. Modifies D0-D3,
; A0-A1 and CCR. Delete tolerates missing files, rename closes its source.
;------------------------------------------------------------------------------
config_delete:
        lea     CONFIG_PATH(a6),a0
        bsr     config_filename
        moveq   #IOA_DELF,d0
        trap    #2
        cmpi.l  #ERR_FDNF,d0
        bne.s   .done
        moveq   #0,d0
.done:
        rts

config_rename:
        bsr.s   config_rename_path
        lea     CONFIG_PATH(a6),a0
        moveq   #OPEN_EXCLUSIVE,d3
        bsr.s   config_open
        tst.l   d0
        bne.s   .done
        bsr.s   config_rename_open
        bra     action_close
.done:
        rts

config_open:
        moveq   #JOB_CURRENT,d1
        moveq   #IOA_OPEN,d0
        trap    #2
        rts

;------------------------------------------------------------------------------
; config_rename_path / config_rename_open
; Input: A6 state. Path takes A1 counted destination leaf; Open takes A0
; already-open exclusive channel. Output: filename in CONFIG_RENAME or
; D0.L rename status. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
config_rename_path:
        lea     CONFIG_RENAME(a6),a0
        bra.s   config_filename
config_rename_open:
        lea     CONFIG_RENAME(a6),a1
        moveq   #IOF_RNAM,d0
        bra     action_io

;------------------------------------------------------------------------------
; config_legacy_open
; Input: A1 primary and A0 recovery suffixes relative to the launch folder,
; A6 valid short directory. Output: D0.L status, owned shared A0 channel
; on success. Modifies D0-D3, A0-A1 and CCR. Never truncate a legacy path
; or send an oversized name to a driver. Only try recovery on absence.
;------------------------------------------------------------------------------
config_legacy_open:
        move.l  a0,-(sp)
        bsr.s   .open
        movea.l (sp)+,a1
        cmpi.l  #ERR_FDNF,d0
        bne.s   .done
.open:
        lea     CONFIG_DIRECTORY(a6),a0
        bsr     navigation_prefix
        addi.w  #NAME_MAX+CONFIG_DIR_LEN,d0
        sub.w   (a0),d0
        cmp.w   (a1),d0
        blo.s   .absent
        moveq   #CONFIG_DIR_LEN,d0
        bra.s   config_open_relative
.absent:
        moveq   #ERR_FDNF,d0
.done:
        rts

;------------------------------------------------------------------------------
; config_open_shared / config_open_relative
; Input: A1 counted suffix, A6 state. Relative also takes D0.W bytes to
; omit from the directory end. Output: D0.L status and owned A0 channel
; on success. Uses CONFIG_PATH. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
config_open_shared:
        moveq   #0,d0
config_open_relative:
        lea     CONFIG_PATH(a6),a0
        bsr.s   config_join
        moveq   #OPEN_SHARED,d3
        bra     config_open

;------------------------------------------------------------------------------
; config_filename / config_join
; Join also takes D0.W bytes to omit from the directory end.
; Input: A0 PATH_SIZE destination, A1 counted leaf, A6 directory prefix.
; Output: A0 counted full pathname. Modifies D0-D2, A0-A1 and CCR.
;------------------------------------------------------------------------------
config_filename:
        moveq   #0,d0
config_join:
        move.l  a0,-(sp)
        move.w  (a1)+,d2
        move.l  a1,-(sp)
        movea.l a0,a1
        lea     CONFIG_DIRECTORY(a6),a0
        move.w  (a0)+,d1
        sub.w   d0,d1
        move.w  d1,d0
        add.w   d2,d1
        move.w  d1,(a1)+
        bsr     bytes_copy
        movea.l (sp)+,a0
        move.w  d2,d0
        bsr     bytes_copy
        movea.l (sp)+,a0
        rts

config_home_name:
        dc.w    4
        dc.b    'HOME'
; Keep this leaf free of underscores. Some host-backed drivers treat the
; first underscore as a hierarchy separator when creating a directory.
config_directory_suffix:
        dc.b    'qf_'
        even
config_main_name:
        dc.w    3
        dc.b    'cfg'
        even
config_new_name:
        dc.w    4
        dc.b    'cnew'
config_old_name:
        dc.w    3
        dc.b    'cbk'
        even
config_lock_name:
        dc.w    4
        dc.b    'clck'
config_legacy_main:
        dc.w    22
        dc.b    'qlfilescfg_config_json'
config_legacy_old:
        dc.w    21
        dc.b    'qlfilescfg_config_old'
        even
