# QL Files

QL Files is a graphical file manager for the Sinclair QL. Browse drives,
navigate through folders, and pin frequently used locations in Favorites.
Copy and move files and folders between drives and QL Files windows,
run QDOS programs, and inspect file properties.
The listing shows filename, size in bytes, and modified date and time, with
folders grouped before files. The default window is 640 × 480 pixels where
the display allows it.

## Requirements

- A Sinclair QL or emulator running SMSQ/E with the Pointer Environment.
- A mouse and a display of at least 324 × 110 pixels.
- A directory device configured in SMSQ/E. Configure your drives and any
  remote server in the operating environment before opening them in QL Files.

## Install and start

Download [qlfiles](bin/qlfiles) and place it on a device your QL can access.
The download already includes a 30-byte Q-emuLator-style QDOS file header
with the executable type and dataspace. The SNL driver reads this header.
With QLbits installed, you can copy the file from `SNL1_` to `WIN1_` and
start it with these commands.

```basic
CP "snl1_qlfiles win1_qlfiles"
EX win1_qlfiles
```

You can also use `EX` directly from the following emulator host drives.

- Q-emuLator and sQLux recognize it in attached host folders.
- SMSQmulator recognizes it through `SFA` drives.
- QPC2 v5 recognizes it through `DOS` drives.

If you need to create a native executable with `SEXEC`, use the program bytes
after the 30-byte header. Specify `11516` bytes of dataspace for QL Files
1.4.0 or `11428` bytes for versions 1.0.0 through 1.3.4.

The title bar shows the installed version.

### Skip devices during startup and refresh

Starting with QL Files 1.3.4, startup and refresh skip network stations
`N1_` through `N8_` and `I1_` through `I8_`. This applies to any driver named exactly
`N` or `I`. Longer names such as `NFA` are unaffected.

QL Files also skips SERNET, PTH and SUB even if you rename those drivers.
SNL drives are still checked. For a directory shortcut, use a DEV alias
that points directly to the underlying directory.

Starting with QL Files 1.1.0, the status bar shows the unit being checked, for
example `Checking FLP1_`. If startup stalls, note the last unit shown.
To skip all units of one or more devices, start a new window with `-s`.

```basic
EX win1_qlfiles;"-s flp"
EX win1_qlfiles;"-s flp,win,ram"
```

Use the device names shown by SMSQ/E, without unit numbers or underscores.
Names are case-insensitive. If you renamed WIN to SSD, use `ssd`.
The list applies to automatic checks in that window, including **F5**.
DEV mappings need an available target. Use `-s dev` to skip alias checks.

QL Files still reads settings beside the executable. Opening a path or
Favorite manually can still access a skipped drive. Launch without `-s`
to clear your exclusions. The automatic exclusions still apply.

## Browse directories

1. Click a device such as `WIN1_` or `SNL2_` in **Devices**, or click a
   saved location in **Favorites**. The sidebar highlights the Favorite or
   drive you clicked. Back and Forward restore the highlight with the location.
2. Double-click a row marked **>** to enter that folder. Click **^** to go
   up one level, **<** or **>** to move through history, or an ancestor in
   the path bar to jump directly to it. If you leave a Favorite by opening
   a subfolder, clicking **^**, or following a breadcrumb, the sidebar
   highlights the drive.
3. Click **[Path]** to enter a full QL directory path. For example, enter
   `win1_sources_` or `snl2_projects_` and press Return. The final
   directory underscore is optional.
4. Click **Name**, **Size**, or **Modified** to sort. Click the same heading
   again to reverse the order. Folders stay above files in either direction.
   Scroll using the arrows or thumb next to an overflowing section. The Up,
   Down, Page Up and Page Down keys scroll the file listing.
5. Click **[X]** or press Escape to close QL Files. If a menu or dialog is
   open, Escape dismisses it first.

To give an existing directory a DEV alias, run a command such as
`DEV_USE 1,"SNL2_"` in SuperBASIC. The **'DEV1_'** row opens the mapped
directory and the path bar shows the actual location. To remove the mapping,
run `DEV_USE 1` and press **F5** in QL Files. Once the scan finishes,
**[Path]** no longer resolves `DEV1_` to its former directory.

Click **[R]** or press **F5** to check for new devices or mappings and reload
shared preferences. Starting with QL Files 1.2.0, both controls also reload
the open directory. A successful reload clears the selection and keeps the
scroll position as far as the updated listing allows.

Select one file or folder to read its full name in the status bar, even if
the listing clips it with dots. With no selection or several items selected,
the status bar shows folder and file counts. If opening another location
fails, the status bar shows the error and the previous listing stays visible.
A disconnected device can take time to report its error.

The Size column fits the largest known file size in the directory, including
files outside the visible rows. Unknown sizes display as a question mark.
Missing dates display as a dash.
The Modified column shows `YYYY-MM-DD HH:MM:SS` at window widths of 360
pixels or more. Narrower windows show the date to leave room for filenames.

## Favorites and window preferences

- Right-click the current path or a folder in the file listing and choose
  **Add to Favorites**. Accept the suggested name or enter your own. The
  sidebar shows the name you chose.
- Click a Favorite to open its directory. Click it again to refresh that
  directory. Right-click a Favorite to rename it, move it up or down, or
  remove the shortcut. These actions leave the directory and its files intact.
- Right-click a device and choose **Hide Device**. To restore a hidden device,
  right-click **Devices**, select **Show Hidden Devices**, then right-click
  the device and choose **Show Device**.
- Drag the title bar to move the window or the **[/]** grip at the bottom
  right to resize it. An outline follows the pointer. Release the mouse button
  to apply the position or size, or press **Esc** during the drag to cancel.
  Each drag uses the current screen bounds.
- Drag the vertical divider to adjust the sidebar width.

Before switching to a smaller screen mode, move and resize the entire window
to fit within the new screen. SMSQ/E can close the job during the mode switch
if the window extends outside those bounds. On QIMSI Gold, `DISP_MODE 6`
leaves 512 × 384 pixels. You can also select the mode before launching QL Files.

On launch QL Files creates the `qlfilescfg_` settings subdirectory beside
the executable and writes an empty `config_json` if needed. For example,
`EX win1_qlfiles` uses `win1_qlfilescfg_config_json`, and
`EX win1_apps_qlfiles` uses `win1_apps_qlfilescfg_config_json`.
Installing `qlfiles` in the same directory as an earlier version reuses
the existing settings.
Use SMSQ/E's **EX** command from a writable directory that supports directory
creation, exclusive file opens, and renaming. The full settings path must
fit the QDOS filename limit. The remembered layout fits within the current
display.

Copies launched from the same directory save changes immediately to the
same settings file. Press **F5** in another window to load the latest Favorites
and hidden-device preferences. Each window keeps its own open location and
history. QL Files holds up to 32 Favorites, 64 hidden devices, and 24 history
locations per window.

## Select and manage files

- Click a row to select it. Ctrl+click toggles individual rows, Shift+click
  selects a range, and Ctrl+A selects the entire directory, including rows
  outside the visible area. Click an empty part of the listing to clear it.
- Right-click a selected row to open its menu and keep the selection.
  Right-click another row to select that item and open its menu. Use
  **Rename** for a single item or **Delete** for one or more items.
- **Rename** opens an editable field with the current name filled in. Use
  Left and Right or click in the field to move the caret. Type to insert at
  the caret. Rub Out (Ctrl+Left) or Backspace removes the character to its
  left, and Ctrl+Right removes the character under it. Click **OK** to save
  or **Cancel** to discard your changes.
- **Delete is permanent.** Starting with QL Files 1.3.0, deleting a nonempty
  folder also deletes all its files and subfolders. Check the selected item
  count and the warning before clicking **Delete**. One confirmation covers
  the entire selection, including every level of each folder. **Cancel** or
  Escape leaves everything untouched.
- Close files and stop other jobs writing to the folder before deleting it.
  On SMSQmulator, a newly created WIN file can be invisible until its first
  close. The drive can allow its folder to be removed in the meantime.
- QL Files protects its active settings folder and its parent folders from
  recursive deletion. If a selected empty folder gains a file while the
  confirmation is open, QL Files leaves that folder in place.
- If an item cannot be removed, QL Files stops deleting that folder and
  continues with the other selected items. Files already deleted cannot be
  restored. The report names the selected item and gives the first error.
  Use **Next** to review additional failures.
- Right-click the current directory path at the top of the window or empty
  space in the listing for **New Folder**, **Select All**, or **Refresh**.
  The path bar works even when files fill the listing. The listing reloads
  after filesystem operations. If a reload fails, use **Refresh** or reopen
  the device before making further changes.

Filesystem support varies by device. Some drivers refuse folder renames,
including SMSQ/E drivers that open folders read-only. QL Files reports the
device error. Pick a device or Favorite to load the first listing. Discovery
shows RAM disks with an initialized medium recorded by SMSQ/E. SMSQmulator's
NFA driver can reject some nested host directories with literal underscores.

## Run programs and inspect files

- Double-click a QDOS executable to run it with no parameters. You can also
  right-click the file and choose **Run**. QL Files identifies executables
  by QDOS file type 1.
- Choose **Run with Parameters...** to enter up to 127 characters. Use Left
  and Right to move through the field. Click **Run** or press Return to
  start the program. An empty field is allowed. Leading and trailing spaces,
  quotes, and letter case are passed through as entered.
- Programs run as separate jobs with no inherited channels. You can continue
  browsing or close QL Files while a launched program runs.
- Right-click a single file and choose **Properties** to see its full path,
  size in bytes, QDOS type, default action, available timestamps, and
  dataspace for executables. Double-clicking other files opens their menu.

## Copy and move files and folders

1. Select one or more items, right-click the selection, and choose **Copy**
   or **Cut**. **Cut** leaves the originals in place until you paste.
2. Open the destination in this window or another QL Files window. Right-click
   the path bar or an empty part of the listing and choose **Paste**. You can
   also right-click a Device or Favorite and paste there while staying in the
   current directory.
3. If a destination file already exists, choose **Replace**, **Replace All**,
   **Skip**, **Skip All**, or **Cancel**. The **All** choices apply to the
   remaining conflicts in this paste. Cancel stops the remaining work.

After moving items between windows, press **F5** in the source window to
update its listing.

Folders are copied recursively. If a folder of the same name already exists,
its contents are merged and conflicting files are handled individually.
Pasting onto the original item or into one of its own subfolders is rejected.
The status bar shows progress. If any items fail, use **Next** in the report
to see the other failures. Report counts refer to the items in the clipboard.
If a nested destination exceeds the QDOS limit of 36 bytes after the device
prefix, including folder names and their underscores, the report gives the
reason and identifies the source that could not be copied.

You can paste a copied selection more than once. Cut removes completed items
from the clipboard and keeps failed, skipped, and pending items for retry.
When a move requires copying, QL Files completes the destination copy before
it starts deleting the source. A failed or canceled folder transfer can leave
files that already copied at the destination.

Windows launched from the same installation share `clipboard_txt` in the
`qlfilescfg_` settings folder. The clipboard survives closing QL Files.
The settings directory path and `clipboard_txt` together must fit the QDOS
filename limit. Paste is omitted when no usable clipboard entries are present.

Copies preserve executable headers and the file metadata supported by both
devices. Replacing an existing file requires a destination driver that can
rename files so it can retain the previous file until the replacement is ready.
If a driver discards required executable metadata, the transfer fails and
the source is kept. A file and a folder sharing a name cannot replace each other.

## Error messages

Paste, Delete, Rename, New Folder, Run, and Properties show errors in a
dialog. Navigation, device refresh, and settings errors appear in the status
bar. The app displays these messages for common QDOS errors and shows the
code for other errors.

| Message | QDOS code |
| --- | --- |
| **Item not found.** | `-7` |
| **Name already exists or conflicts.** | `-8` |
| **File or device in use.** | `-9` |

When two windows edit the same Favorite, the status bar can show
**Favorite changed in another window.**

### Other codes

| Code | What it can mean in QL Files |
| --- | --- |
| `-1` | The operation could not finish, for example when a directory read stops making progress. |
| `-3` | There is too little memory to complete the operation. |
| `-4` | A value or the number of items exceeds a supported limit. |
| `-11` | The destination drive is full. |
| `-12` | A name or path is invalid or too long. |
| `-13` | A transfer to or from the device failed. |
| `-16` | A file or medium error occurred, such as an invalid directory stream. |
| `-19` | The operation or format is unsupported. |
| `-20` | The device or file is read-only. |

Device drivers can return other codes. See the error keys in the
[QDOS/SMS Reference Manual](https://dilwyn.theqlforum.com/docs/manuals/QDOS_SMS%20Reference%20Guide%20v4.8.pdf#page=196).

## Related Projects

Interested in more software for the Sinclair QL? Visit my [GitHub profile](https://github.com/steve-at-oblique) for a collection of my other QL projects.

## License

Copyright 2026 Steve Jennen. Released under the [BSD 2-Clause License](LICENSE).
