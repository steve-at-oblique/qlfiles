# QL Files

QL Files is a graphical file manager for the Sinclair QL. Browse drives,
save favorite folders, copy or move files between windows, run QDOS
programs and choose which viewer or editor opens each kind of file.

[Install and start](#install-and-start) · [Browse](#browse-directories) ·
[Manage files](#manage-files-and-folders) · [Run programs](#run-programs-and-inspect-files) ·
[Viewers and editors](#open-files-in-a-viewer-or-editor) ·
[Favorites](#favorites-and-window-preferences) · [Settings](#settings-and-upgrades) · [Troubleshooting](#troubleshooting)

## Requirements

- A Sinclair QL or emulator running SMSQ/E or QDOS (including Minerva)
  with the Pointer Environment. On QDOS, see the setup below before starting.
- A display of at least 324 × 140 pixels and a way to move the pointer.
  On QDOS or Minerva you can use a mouse, cursor keys or a CTL1 joystick.
- At least one directory device. On QDOS use a Level 2 driver for real
  directories. Set up any remote servers before accessing them in QL Files.
- To save settings and share the clipboard, install QL Files in a writable
  directory that supports creating directories, opening files exclusively
  and renaming files.

## Install and start

1. Download [qlfiles_zip](bin/qlfiles_zip) and use QL Unzip on your QL to
   extract `qlfiles`. This preserves the executable type and dataspace.
2. On SMSQ/E, if you extracted it to `WIN1_`, enter `EX win1_qlfiles` in SuperBASIC.
   On QDOS, follow the steps below.
   Adjust the path if you installed it elsewhere.
3. Click a drive under **Devices** to see its files. Double-click a folder
   to open it. Right-click a file to see what you can do with it.

The title bar shows the installed version. To keep your settings when
upgrading, install the new executable in the same directory. See
[Settings and upgrades](#settings-and-upgrades) if you use older versions.

### Start on QDOS or Minerva

Load `PTR_GEN`. If you use a mouse, load its driver too.
With Toolkit II, use `EX` and give `-h` the directory containing
`qlfiles`. For example, if you installed
QL Files in the root of `WIN1_`, enter

```basic
EX win1_qlfiles;"-h win1_"
```

For an installation in `WIN1_TOOLS_`, use

```basic
EX win1_tools_qlfiles;"-h win1_tools_"
```

Keep the executable named `qlfiles`. QL Files uses this directory for
settings, the shared clipboard and **Ctrl+N**, even after you browse
another drive. New windows inherit the directory.

If moving a CTL1 joystick or pressing a cursor key also scrolls the file
listing, add `-j`. Up and Down then move the pointer without scrolling
the listing. Use Fire or Space to select and Enter for the right-click
action. Fire and Space share a key. With `-j`, either can activate a
dialog button under the pointer. To type a space, move the pointer
over the active text field first.

**Ctrl+N** windows inherit `-j`. You can combine `-j`, `-h` and
`-s` in any order on QDOS and Minerva.

```basic
EW ram1_qlfiles;"-h ram1_ -s flp,win,qub -j"
```

With `-h`, QL Files needs no `WMAN`, `HOT_REXT` or HOME extension.
The option takes precedence over HOME on QDOS. SMSQ/E continues to
use its registered launch path. The `-h` and `-j` options are for QDOS and Minerva.

If you already use the [standalone HOME Thing](https://wlenerz.com/qlstuff/home_thing.zip),
you can omit `-h`. Load `HOT_REXT` before HOME and register the full
filename with `HOME_DEF "QL Files","win1_qlfiles"` before running
`EX win1_qlfiles`. QDOS `EX` does not register the path automatically.
Without either source of the path you can browse, but you may see
**Settings error -12**.

On QDOS, alternating grey rows use a black background. Automatic discovery
uses driver names as configured and skips MDV, DEV, PTH, SUB and SNET.
With RD 2.11 using the name `RAM`, QL Files lists existing RAM disks
without creating new ones. Press **F5** after creating another disk.
Use **[Path]** to enter a location directly, or `-s` to exclude another
name if you have renamed a driver.

### Install from the direct download

You can also download [qlfiles](bin/qlfiles) and run it with `EX` from
an attached host folder in Q-emuLator or sQLux, an `SFA` drive in
SMSQmulator or a `DOS` drive in QPC2 v5.

The SNL driver also recognizes the QDOS header in the download. With
QLbits installed, use these commands to copy the program from `SNL1_`
to `WIN1_` and start it.

```basic
CP "snl1_qlfiles win1_qlfiles"
EX win1_qlfiles
```

If you use `SEXEC` to create a native executable from the direct download,
skip the 30-byte header and save only the program bytes. Specify `19382`
bytes of dataspace.

## Browse directories

| To | Action |
| --- | --- |
| Open another QL Files window | Press **Ctrl+N** while browsing. The new window shifts diagonally when space permits. When there’s room, a small gap separates the windows. Otherwise the windows overlap. A full-screen window may open a slightly smaller copy. The original keeps its location and selection. |
| Open a location | Click a drive in **Devices** or a shortcut in **Favorites**. |
| Enter a folder | Double-click a row marked **>** or right-click it and choose **Open**. |
| Go up | Click **^** for the parent folder or click a folder name in the path bar to jump to it. |
| Go back or forward | Click **<** or **>** in the toolbar. Each window remembers up to 24 locations. |
| Enter a path | Click **[Path]**, type a full directory path such as `win1_sources_` and press Return or click **[Open]**. The final underscore is optional. |
| Refresh | Click **[R]** or press **F5** to reload the directory and shared settings and check for new devices and mappings. Refresh clears the selection. |
| Close QL Files | Click **[X]** or press Escape. Escape dismisses an open menu or dialog first. |

Click **Name**, **Size** or **Modified** to sort. Click the heading again
to reverse the order. Folders always appear first. Use the scrollbars or
press Page Up or Page Down to scroll the listing. Up and Down also scroll
one row at a time unless you started QL Files with `-j`.

On QDOS, a single click normally updates just the selection highlights
and status bar. Double-click the same row to open a folder.

Select one item to see its full name in the status bar. Otherwise the
bar shows folder and file counts. When the drive reports its capacity,
you also see **free/total** space. The default is 512-byte sectors, as in `DIR`.

```text
0 folders, 26 files, 14252/20400 sectors
```

**Left-click the status bar** while the space figures are visible to cycle
through **Sectors → KB → MB → GB → Auto → Sectors**. The resize grip at
the right still resizes the window. Each click saves your choice in the
shared settings. Press **F5** in other open windows to load the change.

QL Files uses 1,024 bytes per KB, 1,024 KB per MB and 1,024 MB per GB.
**Auto** chooses KB, MB or GB using the drive's total capacity and marks
the result with **(Auto)**. Both figures use the same unit and round to
at most two decimal places. Switch to sectors for exact counts if a small
amount rounds to zero.

The counts refer to this folder. The space figures cover the entire drive
and update when you open or refresh a folder. Press **F5** to pick up changes
made elsewhere. If the line would be too long, **D** stands for directories
and **F** for files. If space information is unavailable or cannot be
represented in 32-bit sector counts, the bar shows only the item counts.

File sizes are in bytes. A question mark means the size is unknown and a
dash means the date is unavailable.
Widen the window to at least 360 pixels to see the time as well as the date.

## Manage files and folders

### Select items and open menus

- Click a row to select it. Ctrl+click adds or removes individual items.
  Shift+click selects a range. Ctrl+A selects everything in the directory,
  including items out of view. Click empty space in the listing to deselect.
- Right-click a selected item to act on the whole selection. Right-click
  an unselected item to work with that item alone. Green command text
  indicates what double-clicking will do.
- Right-click the path bar for directory commands, even when the listing
  has no empty space.
- Press Escape or click elsewhere in the same window to dismiss a menu.
  If you switch windows, the menu stays open until you return and dismiss
  it or choose a command.

### Copy and move files and folders

1. Select one or more items, right-click the selection, and choose **Copy**
   or **Cut**. **Cut** leaves the originals in place until you paste.
2. Open the destination in this window or another QL Files window. Right-click
   the path bar or an empty part of the listing and choose **Paste**. You can
   also right-click a Device or Favorite and paste there while staying in the
   current directory.
3. If a destination file already exists, compare **From** (the source) and
   **To** (the existing file). Below each path you'll see the size in bytes
   and the last update date and time. A dash means the information is
   unavailable. Choose **[Replace]** or **[Skip]** for this
   file. **[Replace All]** and **[Skip All]** apply to this conflict and
   any that follow in the same paste. **[Cancel]**, **[X]** or Escape
   stops the remaining work. For a single file, skipping or canceling
   returns you to the browser without a report. Errors still appear, and
   folder or multi-item pastes still show a summary if you skip or cancel.

After moving items between windows, press **F5** in the source window to
update its listing.

Folders are copied recursively. If a folder of the same name already exists,
its contents are merged and conflicting files are handled individually.
Pasting onto the original item or into one of its own subfolders is rejected.
The status bar shows progress. The **Clipboard report** counts completed,
failed and skipped items from the clipboard. Click **[Next]** to review
additional failures. **[Done]**, **[X]** and Escape close the report.
If a nested destination exceeds the QDOS limit of 36 bytes after the device
prefix, including folder names and their underscores, the report gives the
reason and identifies the source that could not be copied.

You can paste a copied selection more than once. Cut removes completed items
from the clipboard and keeps failed, skipped, and pending items for retry.
When a move requires copying, QL Files completes the destination copy before
it starts deleting the source. A failed or canceled folder transfer can leave
files that already copied at the destination.

Windows launched from the same installation share the clipboard in the
`qf_` settings folder. The clipboard survives closing QL Files.
If **Paste** is missing, check that you copied or cut items in a window
started from the same installation.

Copies preserve executable headers and the file metadata supported by both
devices. Replacing an existing file requires a destination driver that can
rename files so it can retain the previous file until the replacement is ready.
If a driver discards required executable metadata, the transfer fails and
the source is kept. A file and a folder sharing a name cannot replace each other.

### Create a folder or rename an item

Right-click the path bar or empty space in the listing and choose
**New Folder**. To rename a file or folder, right-click it and choose
**Rename**. Enter just the name and press Return or click **[OK]**.
Press Escape to cancel.

Click in the name or use Left and Right to move the caret. Rub Out
(Ctrl+Left) or Backspace deletes the character to the left. Ctrl+Right
deletes the character under the caret.

### Delete files and folders

**Deletion is permanent.** Close open files and stop any jobs writing to
the folders first. On SMSQmulator, a new WIN file may be invisible until
it is closed, and the drive may allow its folder to be deleted meanwhile.

Right-click the selection and choose **Delete**. Check the path and, for
multiple items, the selection count. Clicking **[Delete]** also deletes
the contents of selected folders. Return does not confirm deletion.
Press Escape or click **[Cancel]** to keep everything.

QL Files protects its settings folder and its parent folders from recursive
deletion. If an empty folder gains a file while you are confirming deletion,
QL Files leaves that folder in place.

If deletion fails within a folder, QL Files stops deleting that folder and
continues with the other selected items. The **Delete report** shows the
first error for each failed selection. Click **[Next]** to review further
errors or **[Done]** to close the report. Earlier deletions still apply.

## Run programs and inspect files

- By default, double-clicking a QDOS executable runs it with no parameters.
  Right-click and choose **Run** to do this even if you assigned a different
  double-click action. QL Files identifies executables by QDOS file type 1.
- Choose **Run with Parameters...** and check the program path beside **File**.
  Start typing in **Args**. The field scrolls and accepts up to 127 characters.
  Click in the field or use Left and Right to move the caret. Click **[Run]**
  or press Return to start the program. Leave **Args** blank to run without
  parameters. Spaces, quotes and letter case are passed through as entered.
  **[Cancel]**, **[X]** and Escape close the dialog without launching.
- Click **Remember parameters** to save **Args** when the program starts
  successfully. Next time, press Return to reuse the selected text, type
  to replace it, or press Left or Right to edit from the start or end.
- To run with those arguments on double-click, also click **Use these
  parameters on double-click**. The first menu item becomes **Run with
  saved parameters**. Choose **Run** for a one-off launch without arguments.
  Both options start off. Remembering alone keeps your usual double-click action.
- To forget the arguments, clear **Remember parameters** and launch from
  the dialog. This also turns off their use on double-click. Canceling or
  a failed launch leaves both settings unchanged.
- Programs run as separate jobs with no inherited channels. You can continue
  browsing or close QL Files while a launched program runs.
- Right-click a single file and choose **Properties** to see its name, full
  path, size in bytes, QDOS type, available timestamps and executable
  dataspace. **Viewer** and **Editor** show the associated programs.
  **Double-click** shows the QL Files action before any FileInfo II fallback. Close this read-only
  dialog with **[Done]**, **[X]**, Return or Escape.

## Open files in a viewer or editor

### Open a file once or set a default

Right-click a data file and choose **Open With...**. Enter the full path
to the program in **Program**. Leave **Args** blank to pass the full file
path, or press Tab to enter arguments. Click **[Next]** to cycle through
saved programs and their arguments. **[Clear]** empties both fields.

Under **Use for**, check the name or suffix and choose how to use the program.

- **Once** opens the file without changing your rules. This is the default.
- **View** saves the program as the viewer and makes View the double-click action.
- **Edit** saves the program as the editor and makes Edit the double-click action.

Press Return or click **[Open]**. QL Files saves a new default only after
the program starts. **[Cancel]**, **[X]** and Escape close the dialog
without launching or saving.

Right-click a file to choose **View** or **Edit** whenever those programs
are configured. Check **Properties** for the full program paths and the
configured QL Files double-click action. For executables, use **[Apps]** with a
`#1` rule to assign a viewer or editor. **Open With...** is available
only for data files.

### Open a data file with FileInfo II

If you use FileInfo II, load your configured copy with
`LRESPR win1_FileInfo2_bin` (adjust the path as needed). QL Files detects
it when you open a data file or its menu. Both FileInfo II and QMenu are
optional.

- Right-click one data file. **Open with FileInfo II** appears when
  FileInfo II offers an action for that file. Choosing it leaves your
  QL Files settings unchanged.
- On double-click, any matching QL Files rule takes priority, including
  **Auto**, **Menu**, type rules and the QL Files `*` rule. With no matching
  rule, an eligible FileInfo II extension opens automatically. The menu
  shows **Open with FileInfo II** first in this case.
- If only the FileInfo II `*` wildcard matches, double-click still opens
  the usual menu. Choose **Open with FileInfo II** to use the wildcard.
  Executables and folders keep their usual behavior.

FileInfo II starts the program and handles multiple actions. With QMenu
it can offer a choice. Escape cancels that choice. Without QMenu it uses
the first eligible action. A failed launch can display **Run failed**.

### Set up a viewer or editor for a file type

1. Click **[Apps]** in the title bar. If you already have rules, click **[New]**.
2. To edit text files with QLvi, enter `_txt` in **Match**, replacing any
   suggested `*`.
3. Enter the full path to QLvi in **Editor**, for example `win1_qlvi`.
   Leave its **Args** blank.
4. Choose **Edit** in the **Double-click** row and press Return to save.
   Double-click a file such as `notes_txt` to open it.

You can configure a separate **Viewer** and **Editor** for each rule.
These examples assume you installed the programs on WIN1. All are optional.

| Program | Example path | Args | Result |
| --- | --- | --- | --- |
| QLvi | `win1_qlvi` | Leave blank | Edit the selected file |
| QED | `win1_qed` | Leave blank | Edit the selected file |
| QLcat | `win1_qlcat` | `-n "%f"` | Show numbered lines in SuperBASIC channel #1 |

Use Ctrl+C to switch to SuperBASIC to see QLcat output if needed.
Each program must be a QDOS executable. Resident SuperBASIC commands
cannot be entered as program paths.

Blank **Args** passes the full filename. To add options, put `%f` where
the full filename belongs and include any quotes the program needs.
Use `%%` for a literal percent sign. The template can contain up to 63
bytes. If the expanded arguments exceed 127 bytes, the launch is canceled.

### Choose which files a rule applies to

Enter one pattern per rule in **Match**. You can save up to 16 rules.
QL Files ignores letter case and checks for matches in the following order.

| Match | Applies to |
| --- | --- |
| `=fname` | An exact filename in any directory. Replace `fname` with the name you want, for example `=notes`. |
| `_txt` or `.txt` | Names ending in the specified suffix. The longest match wins. Use separate rules for the two endings. |
| `#0` | Files of QDOS type 0. Use a decimal type from 0 to 254. |
| `*` | Fallback for other files |

Leave a viewer or editor blank to use that program and its arguments
from the `*` rule. The **Double-click** row chooses what happens when you
double-click a matching file. **Auto** runs executables and shows the menu for other
files. **Menu** always asks. **View** or **Edit** opens the corresponding
program. For executables, a filename, suffix or type rule can override
**Run**. Enabling **Use these parameters on double-click** takes priority
over that rule for the individual program.

### Change or remove a rule

Use **[<]** and **[>]** in **File associations** to find the rule.
Click a field or use Tab, Up or Down to move between fields. Click **[OK]**
or press Return to save. Press Escape to discard edits. Click **[Remove]**
twice to delete a saved rule. If another window changed the same rule,
reopen **[Apps]** to review the current settings.

## Favorites and window preferences

- Right-click the current path or a folder in the file listing and choose
  **Add to Favorites**. Check the path above **Name**, then accept the
  suggested name or type your own. **Rename Favorite** changes only the
  sidebar name. In either dialog, press Return or click **[OK]** to save.
  **[Cancel]**, **[X]** and Escape discard your changes.
- Click a Favorite to open its directory. Click it again to refresh that
  directory. Right-click a Favorite to rename it, move it up or down, or
  remove the shortcut. These actions leave the directory and its files intact.
- Right-click a device and choose **Hide Device**. To restore a hidden device,
  right-click **Devices**, select **Show Hidden Devices**, then right-click
  the device and choose **Show Device**.
- A thin green border marks the window edges when applications overlap.
  Drag the title bar to move the window or the **[/]** grip at the bottom
  right to resize it. An outline follows the pointer. Release the mouse button
  to apply the position or size, or press **Escape** during the drag to cancel.
- With `-j` on QDOS or Minerva, point at the title bar to move the window
  or the **[/]** grip to resize it. Tap **Fire** once to grab the outline.
  Move the pointer, then tap **Fire** again to finish. **Escape** cancels.
  You can also use **Space** if it normally selects files on your system.
  If the window fills the screen, shrink it first to make room to move.
- Drag the vertical divider to adjust the sidebar width. A vertical line
  shows where the divider will land. Release the mouse button to apply the
  width or press **Escape** to cancel. With `-j`, tap **Fire** once to grab
  the divider and again to set its position.

Before switching to a smaller screen mode, move and resize the entire window
to fit within the new screen. SMSQ/E can close the job during the mode switch
if the window extends outside those bounds. On QIMSI Gold, `DISP_MODE 6`
leaves 512 × 384 pixels. You can also select the mode before launching QL Files.

## Settings and upgrades

QL Files 2.10.0 reads older settings with sectors as the default. When it
saves settings, it writes `spaceUnit` even for sectors. **Before returning
to 2.9.0**, close QL Files, back up `qf_cfg` and remove the entire
`"spaceUnit"` line including its trailing comma. Otherwise 2.9.0 reports
**Check JSON. Saving paused.** and uses defaults.

On first launch, QL Files creates the `qf_` settings folder if it is missing.
The installation directory must be writable for this to work. For example, running
`EX win1_apps_qlfiles` on SMSQ/E or `EX win1_apps_qlfiles;"-h win1_apps_"`
on QDOS saves settings in `win1_apps_qf_cfg` and the clipboard
in `win1_apps_qf_clp`. Reserve this folder for QL Files. The installation
path can use up to 29 bytes after the device prefix, including the final
underscore. This leaves seven bytes for `qf_` and a four-byte filename.

### Files in the settings folder

| Filename | Purpose |
| --- | --- |
| `cfg` | Settings in JSON, including Favorites, hidden devices, associations and saved parameters |
| `clp` | Clipboard containing the Cut or Copy command and the selected paths |
| `cnew` | Temporary file for new settings |
| `cbk` | Previous settings kept during a save for recovery |
| `clck` | Lock that coordinates settings changes between windows |
| `pnew` | Temporary file for a new clipboard |
| `pbk` | Previous clipboard kept during an update for recovery |
| `plck` | Lock that coordinates clipboard changes between windows |

The lock files can remain after you close QL Files. Leave them in place.

### Moving or upgrading QL Files

To move QL Files, close all copies and copy `qlfiles` and the entire `qf_`
folder together to the new location. The filenames are the same at every
supported directory depth. Saved paths still point to their original
locations, including the paths on the clipboard.

To upgrade, close all running copies and install the new executable in the
same directory. On first launch, QL Files 2.2.0 copies your settings from
`qlfilescfg_config_json` and your Cut or Copy list from
`qlfilescfg_clipboard_txt`. It checks each file separately and keeps any
settings or clipboard already in `qf_`. With no previous settings, QL Files
starts with defaults.

The original `qlfilescfg_` folder stays untouched. Keep it if you might go
back to an older version. Changes made in the new version stay in `qf_`.
If an import fails, check the original file and write access, then restart
QL Files to retry. Versions before 1.5.0 cannot read file associations,
and versions before 2.1.0 cannot read saved parameters.

Windows started from the same directory share Favorites, hidden devices,
file associations and saved program parameters. Press **F5** in
other windows to load them. Each window keeps its own location and history.
You can save up to 32 Favorites and hide up to 64 devices.

QL Files remembers arguments for up to 16 executable paths. Copies in
different folders can have different arguments. If you move or rename a
program, the settings stay with its old path. Arguments are stored as
plain text in `cfg`, so avoid saving passwords. To free a slot
for a program you no longer have, back up the file and remove its entry
from the `parameters` array.

### Edit associations in JSON

You can also edit `cfg` in a text editor. For an installation at
`win1_qlfiles`, the file is `win1_qf_cfg`. Back it up first
and avoid changing settings in QL Files while editing the file.

If you see **Check JSON. Saving paused.**, QL Files has left your settings
file untouched. You can keep browsing with defaults. Check the file for
typos, unsupported fields or excessive length. Correct it or restore your
backup, then press **F5** in each open window to reload the settings.
Repeat any settings changes you tried to save while the warning was active.

If a save fails while you're editing a rule in **[Apps]**, the dialog keeps
your edits. **Draft** appears if the saved position is no longer available.
After repairing the file, click **[OK]** to retry, or cancel and press **F5**.

Here is a minimal example. In an existing file, add or update just the
`associations` array inside the outer braces. Keep the other settings and
separate fields with commas.

```json
{
  "associations": [
    {"match": "*", "viewer": "win1_qlcat", "viewArgs": "-n \"%f\"", "default": "Auto"},
    {"match": "_txt", "editor": "win1_qed", "default": "Edit"},
    {"match": "_asm", "editor": "win1_qlvi", "default": "Edit"}
  ]
}
```

Use the field names exactly as shown. The optional editor argument field
is `editArgs`. Omit unused fields instead of typing empty strings. Each
`match` must be unique. Use plain ASCII and preserve any existing
`\u00XX` escapes for QL characters. Save the file, reopen QL Files and
check **[Apps]** before changing other settings.

## Troubleshooting

### Startup or refresh stalls

The status bar shows which unit QL Files is checking, for example
`Checking FLP1_`. If a device is slow or unavailable, start a new
window with `-s` to skip all units of that device.

```basic
EX win1_qlfiles;"-s flp"
EX win1_qlfiles;"-s flp,win,ram"
```

Use the current device names, without unit numbers or underscores.
Names are case-insensitive. If you renamed WIN to SSD, use `ssd`.
The list applies to automatic checks in that window, including **F5**.
DEV mappings need an available target. Use `-s dev` to skip alias checks.
If you need the same exclusions in another window, repeat the `EX`
command with `-s`. **Ctrl+N** starts with the usual device checks.

QL Files still reads settings beside the executable. Opening a path or
Favorite manually can still access a skipped drive. Launch without `-s`
to clear your exclusions. The automatic exclusions still apply.

### A drive or folder is missing

- Press **F5** after connecting a drive or changing a mapping. Right-click
  **Devices** and choose **Show Hidden Devices**. RAM disks must be
  initialized before they appear. On QDOS and Minerva, detection depends
  on the RAM disk driver and has been tested with RD 2.11.
- QL Files skips network stations `N1_` through `N8_` and `I1_` through
  `I8_` for drivers named exactly `N` or `I`. On SMSQ/E it also skips SERNET, PTH
  and SUB even if renamed. NFA and SNL drives are still checked.
- On SMSQ/E, use a DEV alias as a shortcut pointing directly to the
  directory. For example, enter `DEV_USE 1,"SNL2_"` in SuperBASIC and
  press **F5** in QL Files. Click `DEV1_` to open the mapped location.
  To remove the alias, enter `DEV_USE 1` and press **F5** again.
- SMSQmulator's NFA driver can reject nested host directories with
  literal underscores in their names.

### A file operation fails

If **Ctrl+N** shows **Run failed**, check that the executable is still at
its original path. If the launcher did not supply the program's full
filename to SMSQ/E, start QL Files with `EX` from SuperBASIC. On QDOS,
check that `-h` names the directory containing `qlfiles`, or check the
filename in `HOME_DEF` if you use HOME. Then restart QL Files.

If a directory fails to open, the previous listing stays visible. Check
the status bar for the error. If the listing fails to reload after a
change, right-click the path bar and choose **Refresh** or reopen the
device before making further changes.

Some devices do not support renaming folders. For settings and clipboard
errors, check that the directory is writable and that the paths to
the `qf_` folder and its files fit the QDOS limit of 36 bytes after the
device prefix. Allow seven bytes for `qf_` and the longest filename.

### Error messages

If Rename, New Folder, Run or Properties fails, the dialog shows the attempted
name or file and the reason. Click **[Done]** or **[X]**, or press Return or
Escape to close it. Paste and Delete have their own reports.
Navigation, device refresh and settings errors appear in the status
bar. If you see a code, use the table below to decide what to check.

| Code | What to check |
| --- | --- |
| `-1` | The operation could not finish. Check that the drive is responding. |
| `-3` | Memory is low. Close unused programs and try again. |
| `-4` | A value or item count exceeds a supported limit. |
| `-7` | **Item not found.** Refresh the directory and check the path. |
| `-8` | **Name already exists or conflicts.** Check for a file or folder with the same name. |
| `-9` | **File or device in use.** Close any other program using it and try again. |
| `-11` | The destination drive is full. Free space or choose another drive. |
| `-12` | Check for an invalid or overly long name or path. |
| `-13` | A transfer failed. Check the device connection. |
| `-16` | Check that the file or medium is readable. |
| `-19` | Check whether the device supports the operation or format. |
| `-20` | The file or medium is read-only. Choose a writable destination. |

If another window changed a Favorite, press **F5** to reload the shared
Favorites before trying again.

Device drivers can return other codes. See the error keys in the
[QDOS/SMS Reference Manual](https://dilwyn.theqlforum.com/docs/manuals/QDOS_SMS%20Reference%20Guide%20v4.8.pdf#page=196).

## Related Projects

Interested in more software for the Sinclair QL? Visit my [GitHub profile](https://github.com/steve-at-oblique) for a collection of my other QL projects.

## License

Copyright 2026 Steve Jennen. Released under the [BSD 2-Clause License](LICENSE).
