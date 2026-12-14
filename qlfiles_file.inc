;==============================================================================
; QL Files
;==============================================================================
; File:        qlfiles_file.inc
; Author:      Steve Jennen
; Copyright:   (c) 2026 Steve Jennen
; License:     BSD 2-Clause
; SPDX-License-Identifier: BSD-2-Clause
;
; Single-file actions, metadata display and independent QDOS job loading.
;==============================================================================

JOB_HEADER_SIZE equ     $68                    ; JCB end, immediately before code
JOB_SAVED_SP    equ     $5c-JOB_HEADER_SIZE     ; saved A7 relative to code
RUN_PRIORITY    equ     32
HOME_CALL_STR   equ     $c1000000              ; HOME Thing caller-supplied string

;------------------------------------------------------------------------------
; file_activate
; Input: A2 clicked row, D4.L index plus one, D5.W screen row, A6 state.
; Output: enters a folder, runs a type 1 file, or opens the file action menu.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
file_activate:
        cmpi.b  #TYPE_DIR,ROW_TYPE(a2)
        beq     app_enter
        tst.b   LIST_STALE(a6)
        bne.s   .done
        cmpi.b  #TYPE_EXEC,ROW_TYPE(a2)
        bne     popup_menu
        bsr     action_row_path
        bra.s   file_run_empty
.done:
        rts

;------------------------------------------------------------------------------
; file_menu_action
; Input: D5.W selected action row, A6 state with one selected file. Output:
; properties, launch, or parameter prompt. Modifies D0-D3, D4, A0-A2 and CCR.
;------------------------------------------------------------------------------
file_menu_action:
        bsr     selection_selected_row
        bsr     action_row_path
        tst.b   FILE_MENU_EXEC(a6)
        beq     file_properties
        cmpi.w  #FILE_MENU_FIRST,d5
        beq.s   file_run_empty
        cmpi.w  #FILE_MENU_FIRST+1,d5
        bne     file_properties
        clr.w   EDIT_NAME(a6)
        clr.w   EDIT_CURSOR(a6)
        move.w  #PARAM_MAX,EDIT_LIMIT(a6)
        moveq   #POP_RUN_PARAMS,d0
        bra     popup_dialog

;------------------------------------------------------------------------------
; file_run_empty / file_run_params
; Input: A6 ACTION_PATH and, for Params, EDIT_NAME as a counted command.
; Output: starts an independent job or shows the launch error. Closes the
; prompt and schedules repaint. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
file_run_empty:
        lea     empty_command(pc),a1
        bra.s   file_run
file_run_params:
        lea     EDIT_NAME(a6),a1
file_run:
        clr.b   POPUP_KIND(a6)
        st      DRAW_PENDING(a6)
        lea     ACTION_PATH(a6),a0
        bsr.s   file_launch
        tst.l   d0
        beq.s   .done
        move.l  d0,ACTION_ERROR(a6)
        moveq   #POP_RUN_ERROR,d0
        bra     popup_dialog
.done:
        rts

;------------------------------------------------------------------------------
; file_launch
; Input: A0 fully qualified executable path, A1 counted command (0..32767
; bytes). Output: D0.L status, D1.L started job ID on success. Modifies D0-D3,
; A0-A1 and CCR. Uses the same shared channel for validation and loading.
; Owns the new job until activation succeeds; closes the file on every path.
; A2 holds the job code base, A3/A4 the command and path, A5 the file channel.
; D4 holds payload length, D5 the job ID, and D6 the rounded command length.
;------------------------------------------------------------------------------
file_launch:
        movem.l d4-d6/a2-a5,-(sp)
        movea.l a0,a4
        movea.l a1,a3
        moveq   #OPEN_SHARED,d3
        moveq   #JOB_CURRENT,d1
        moveq   #IOA_OPEN,d0
        trap    #2
        tst.l   d0
        bne     .done
        movea.l a0,a5
        lea     -HDR_PORTABLE(sp),sp
        movea.l sp,a1
        moveq   #0,d1
        moveq   #HDR_PORTABLE,d2
        moveq   #IOF_RHDR,d0
        bsr     action_io
        moveq   #0,d2
        move.b  HDR_TYPE(sp),d2
        move.l  HDR_LENGTH(sp),d4
        move.l  HDR_DATA(sp),d3
        lea     HDR_PORTABLE(sp),sp
        tst.l   d0
        bne.s   .close_only
        cmpi.w  #HDR_PORTABLE,d1
        blo.s   .bad_header
        cmpi.b  #TYPE_EXEC,d2
        bne.s   .not_exec
        cmpi.l  #2,d4
        blt.s   .bad_header
        tst.l   d3
        bmi.s   .bad_header

        ; Reserve the rounded command bytes as well as the two EXEC words.
        ; Include the JCB and rounding in the overflow check before SMS.CRJB.
        moveq   #0,d6
        move.w  (a3),d6
        addq.l  #1,d6
        bclr    #0,d6
        addq.l  #1,d3
        bvs.s   .bad_header
        bclr    #0,d3
        addq.l  #4,d3
        bvs.s   .bad_header
        add.l   d6,d3
        bvs.s   .bad_header
        move.l  d4,d2
        addq.l  #1,d2
        bvs.s   .bad_header
        bclr    #0,d2
        move.l  d2,d0
        add.l   d3,d0
        bvs.s   .bad_header
        addi.l  #JOB_HEADER_SIZE+8,d0
        bvs.s   .bad_header

        moveq   #0,d1                          ; Job 0 owns the independent job
        suba.l  a1,a1
        moveq   #SMS_CRJB,d0
        trap    #1
        tst.l   d0
        beq.s   .load
        bra.s   .close_only
.not_exec:
        move.l  #FILE_NOT_EXEC,d0
        bra.s   .close_only
.bad_header:
        moveq   #ERR_FERR,d0
.close_only:
        movea.l a5,a0
        bsr     action_close
        bra.s   .done
.load:
        move.l  d1,d5
        movea.l a0,a2
        movea.l a0,a1
        movea.l a5,a0
        move.l  d4,d2
        moveq   #-1,d3
        moveq   #IOF_LOAD,d0
        trap    #3
        tst.l   d0
        bne.s   .close_loaded
        suba.l  a2,a1
        cmpa.l  d4,a1
        beq.s   .close_loaded
        moveq   #ERR_EOF,d0
.close_loaded:
        movea.l a5,a0
        bsr     action_close
        bne.s   .remove

        movea.l JOB_SAVED_SP(a2),a1
        suba.l  d6,a1                         ; SMS.CRJB left two zero words
        move.l  a1,JOB_SAVED_SP(a2)
        clr.w   (a1)+                         ; no inherited channel IDs
        movea.l a3,a0
        move.w  (a0)+,d0
        move.w  d0,(a1)+
        bsr     bytes_copy
        move.l  d5,d1
        movea.l a4,a1
        bsr.s   file_set_home
        move.l  d5,d1
        moveq   #RUN_PRIORITY,d2
        moveq   #0,d3                         ; resume QL Files immediately
        moveq   #SMS_ACJB,d0
        trap    #1
        tst.l   d0
        beq.s   .started
.remove:
        move.l  d0,-(sp)
        move.l  d0,d3
        move.l  d5,d1
        moveq   #SMS_FRJB,d0
        trap    #1
        move.l  (sp)+,d0
        bra.s   .done
.started:
        move.l  d5,d1
.done:
        movem.l (sp)+,d4-d6/a2-a5
        rts

;------------------------------------------------------------------------------
; file_set_home
; Input: D1.L inactive job ID and A1 counted executable path. Output: best
; effort registration of its HOME filename, as for SMSQ/E EX. Modifies
; D0-D3, A0-A2 and CCR. Releases the Thing if acquired. EX also continues
; when HOME is unavailable.
;------------------------------------------------------------------------------
file_set_home:
        move.l  a1,-(sp)
        move.l  #HOME_CALL_STR,-(sp)
        move.l  d1,-(sp)
        lea     config_home_name(pc),a0
        moveq   #JOB_CURRENT,d1
        move.l  #'SETH',d2
        moveq   #0,d3
        moveq   #SMS_UTHG,d0
        bsr     thing_call
        tst.l   d0
        bne.s   .done
        movea.l a1,a0
        movea.l sp,a1
        jsr     TH_CODE(a0)
        lea     config_home_name(pc),a0
        moveq   #JOB_CURRENT,d1
        moveq   #SMS_FTHG,d0
        bsr     thing_call
.done:
        lea     12(sp),sp
        rts

;------------------------------------------------------------------------------
; file_properties
; Input: A6 state with ACTION_PATH and one selected file. Output: read-only
; snapshot or read error dialog. Modifies D0-D3, A0-A1 and CCR. The modal
; dialog holds DIR_BUFFER until dismissed, so no new directory scan uses it.
;------------------------------------------------------------------------------
file_properties:
        lea     ACTION_PATH(a6),a0
        lea     DIR_BUFFER(a6),a1
        moveq   #HDR_SIZE,d2
        bsr     directory_read_header
        tst.l   d0
        bne.s   .error
        cmpi.w  #HDR_PORTABLE,d1
        bhs.s   .dates
        moveq   #ERR_FERR,d0
.error:
        move.l  d0,ACTION_ERROR(a6)
        moveq   #POP_PROPERTIES_ERROR,d0
        bra     popup_dialog
.dates:
        cmpi.w  #HDR_SIZE,d1
        bhs.s   .show
        clr.l   DIR_BUFFER+HDR_BACKUP(a6)
        cmpi.w  #HDR_DATE+4,d1
        bhs.s   .show
        clr.l   DIR_BUFFER+HDR_DATE(a6)
.show:
        moveq   #POP_PROPERTIES,d0
        bra     popup_dialog

;------------------------------------------------------------------------------
; file_menu_draw / file_properties_draw
; Input: D4.W screen row, D6.W popup column, A6 state. Menu starts at the
; last management action. Properties starts at the top of the dialog.
; Output: draws the file actions or loaded metadata. Modifies D0-D4, A0-A2
; and CCR.
;------------------------------------------------------------------------------
file_menu_draw:
        tst.b   FILE_MENU_EXEC(a6)
        beq.s   .properties
        addq.w  #1,d4
        lea     run_label(pc),a1
        bsr     popup_line
        addq.w  #1,d4
        lea     run_params_label(pc),a1
        bsr     popup_line
.properties:
        addq.w  #1,d4
        lea     properties_label(pc),a1
        bra     popup_line

file_properties_draw:
        lea     DIR_BUFFER(a6),a2
        addq.w  #1,d4
        lea     properties_label(pc),a1
        bsr     popup_line
        addq.w  #1,d4
        lea     SELECT_NAME(a6),a1
        bsr     popup_line
        addq.w  #1,d4
        bsr     file_path_line
        addq.w  #1,d4
        lea     property_size(pc),a0
        bsr     file_property_prefix
        move.l  HDR_LENGTH(a2),d0
        bsr     format_uint
        bsr     popup_buffer
        addq.w  #1,d4
        lea     property_type(pc),a0
        bsr     file_property_prefix
        moveq   #0,d0
        move.b  HDR_TYPE(a2),d0
        bsr     format_uint
        lea     property_no_default(pc),a0
        cmpi.b  #TYPE_EXEC,HDR_TYPE(a2)
        bne.s   .default
        lea     property_run_default(pc),a0
.default:
        move.w  (a0)+,d0
        bsr     bytes_copy
        bsr     popup_buffer
        addq.w  #1,d4
        cmpi.b  #TYPE_EXEC,HDR_TYPE(a2)
        bne.s   .dates
        lea     property_data(pc),a0
        bsr.s   file_property_prefix
        move.l  HDR_DATA(a2),d0
        bsr     format_uint
        bsr     popup_buffer
.dates:
        addq.w  #1,d4
        lea     property_modified(pc),a0
        move.l  HDR_DATE(a2),d0
        bsr.s   file_property_date
        addq.w  #1,d4
        lea     property_backup(pc),a0
        move.l  HDR_BACKUP(a2),d0
        bsr.s   file_property_date
        addq.w  #1,d4
        lea     done_button(pc),a1
        bra     popup_line

;------------------------------------------------------------------------------
; file_path_line
; Input: A6 ACTION_PATH, D4.W row and D6.W popup column. Output: full path
; with control bytes made visible. Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
file_path_line:
        lea     ACTION_PATH(a6),a0
        move.w  (a0)+,d0
        lea     TEXT_BUFFER(a6),a1
        moveq   #PATH_MAX,d1
        bsr     format_name
        bra     popup_buffer

;------------------------------------------------------------------------------
; file_property_date / file_property_prefix
; Input: A0 counted label and A6 state. Prefix copies the label into the
; text buffer, returning A1 after it. Date also takes D0.L QDOS timestamp,
; D4.W row and D6.W popup column and draws the label and timestamp, or a dash.
; Modifies D0-D3, A0-A1 and CCR.
;------------------------------------------------------------------------------
file_property_date:
        move.l  d0,-(sp)
        bsr.s   file_property_prefix
        move.l  (sp)+,d0
        beq.s   .missing
        bsr     format_timestamp
        bra     popup_buffer
.missing:
        move.b  #'-',(a1)+
        bra     popup_buffer
file_property_prefix:
        lea     TEXT_BUFFER(a6),a1
        move.w  (a0)+,d0
        bra     bytes_copy

empty_command:   dc.w 0
run_label:       dc.w 3
                 dc.b 'Run'
                 even
run_params_label: dc.w 22
                  dc.b 'Run with Parameters...'
properties_label: dc.w 10
                  dc.b 'Properties'
params_label:    dc.w 14
                 dc.b 'Run parameters'
run_button:      dc.w 5
                 dc.b '[Run]'
                 even
run_error_label: dc.w 10
                 dc.b 'Run failed'
properties_error_label: dc.w 22
                        dc.b 'Cannot read properties'
error_file_not_exec: dc.w 26
                     dc.b 'File is not a QDOS program'
property_size:   dc.w 13
                 dc.b 'Size (bytes) '
                 even
property_type:   dc.w 10
                 dc.b 'QDOS type '
property_no_default: dc.w 15
                     dc.b '   Default none'
                     even
property_run_default: dc.w 14
                      dc.b '   Default Run'
property_data:   dc.w 18
                 dc.b 'Dataspace (bytes) '
property_modified: dc.w 9
                   dc.b 'Modified '
                   even
property_backup: dc.w 7
                 dc.b 'Backup '
                 even
