# QL Files

QL Files is a graphical file manager for the Sinclair QL. Browse drives,
navigate through folders, and pin frequently used locations in Favorites.
Copy and move files and folders between drives and QL Files windows,
run QDOS programs, open documents in your preferred viewers and editors,
and inspect file properties.
The listing shows filename, size in bytes, and modified date and time, with
folders grouped before files. The default window is 640 × 480 pixels where
the display allows it.

## Requirements

- A Sinclair QL or emulator running SMSQ/E with the Pointer Environment.
- A mouse and a display of at least 324 × 140 pixels.
- A directory device configured in SMSQ/E. Configure your drives and any
  remote server in the operating environment before opening them in QL Files.

## Install and start

Download [qlfiles_zip](bin/qlfiles_zip), a ZIP archive created on a
Sinclair QL. Use QL Unzip on your QL to extract `qlfiles` with its
executable type and dataspace intact. If you extract it to
`WIN1_`, start it with `EX win1_qlfiles`.

Alternatively, download [qlfiles](bin/qlfiles) and place it on a device
your QL can access.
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

If you use `SEXEC` to create a native executable from the direct download,
skip the 30-byte header and save only the program bytes. Specify `16524`
bytes of dataspace.

The title bar shows the installed version.

Opening a right-click menu or choosing a command such as **Run with
Parameters** keeps the listing visible. If there isn't enough memory to
open a menu, QL Files reports the error in the status bar. Dialogs save
the area they cover. If that area can't be restored or the listing has
changed, QL Files redraws the window.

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
3. Click **[Path]** to edit the current directory path. The caret starts at
   the end. Enter a full path such as `win1_sources_` or `snl2_projects_`
   and click **[Open]** or press Return. The final underscore is optional.
   **[Cancel]**, the dialog's **[X]** and Escape leave the directory unchanged.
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

Click **[R]** or press **F5** to reload the open directory and shared
preferences and check for new devices or mappings. The listing updates
once and stays visible while device checks finish. A successful reload
clears the selection and keeps the scroll position as far as the updated
listing allows.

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
the existing settings. Close older copies before saving your first file
association. Versions before 1.5.0 cannot read settings containing rules.
Use SMSQ/E's **EX** command from a writable directory that supports directory
creation, exclusive file opens, and renaming. The full settings path must
fit the QDOS filename limit. The remembered layout fits within the current
display.

Copies launched from the same directory save changes immediately to the
same settings file. Press **F5** in another window to load the latest Favorites,
hidden devices and file associations. Each window keeps its own open location and
history. QL Files holds up to 32 Favorites, 64 hidden devices, and 24 history
locations per window.

## Select and manage files

- Click a row to select it. Ctrl+click toggles individual rows, Shift+click
  selects a range, and Ctrl+A selects the entire directory, including rows
  outside the visible area. Click an empty part of the listing to clear it.
- Right-click a selected row to open its menu and keep the selection.
  Right-click another row to select that item and open its menu.
- For one folder, choose **Open** to enter it just as you would by
  double-clicking. **Add to Favorites** saves a shortcut. The next pair
  of commands is **Cut** and **Copy**, followed by **Rename** and **Delete**.
- With several items selected, **Cut** and **Copy** appear together above
  **Delete**. Each command applies to the entire selection.
- Right-click menus use **Roomy** spacing (16 pixels per command) and
  switch to **Compact** (12 pixels) when the full menu would be too tall.
  Green lines separate command groups. Green text marks the double-click
  action when it opens a folder or launches a program.
- Move the pointer to highlight a command in green. Click anywhere in the
  highlighted row to choose it. Moving outside the window and back keeps
  the menu open without redrawing the listing. Separators and unavailable
  commands do nothing. Press Escape or click outside the menu to dismiss it.
- **Rename** shows the original path and fills in the current name.
  **New Folder** shows the parent path and starts with a blank name.
  Both dialogs put the caret in **Name**. Enter just the name. Use
  Left and Right or click in the field to move the caret. Type to insert at
  the caret. Rub Out (Ctrl+Left) or Backspace removes the character to its
  left, and Ctrl+Right removes the character under it. Press Return or click
  **[OK]** to save. **[Cancel]**, **[X]** and Escape discard your changes.
- **Delete is permanent.** For one item, check its full path. For several
  items, check the directory path and selected item count. A warning appears
  when deletion includes the contents of a folder. Clicking **[Delete]**
  confirms the entire selection, including all files and subfolders inside
  those folders. Return does not confirm deletion. **[Cancel]**, **[X]**
  and Escape leave the selection and its contents intact.
- Close files and stop other jobs writing to the folder before deleting it.
  On SMSQmulator, a newly created WIN file can be invisible until its first
  close. The drive can allow its folder to be removed in the meantime.
- QL Files protects its active settings folder and its parent folders from
  recursive deletion. If a selected empty folder gains a file while the
  confirmation is open, QL Files leaves that folder in place.
- If an item cannot be removed, QL Files stops deleting that folder and
  continues with the other selected items. Files already deleted cannot be
  restored. The **Delete report** shows the path of each failed selection
  and the first error encountered for that item. Click **[Next]** to review
  another failure. **[Done]**, **[X]** and Escape close the report.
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

- By default, double-clicking a QDOS executable runs it with no parameters.
  Right-click and choose **Run** to do this even if you assigned a different
  double-click action. QL Files identifies executables by QDOS file type 1.
- Choose **Run with Parameters...** and check the program path beside **File**.
  Start typing in **Args**. The field scrolls and accepts up to 127 characters.
  Click in the field or use Left and Right to move the caret. Click **[Run]**
  or press Return to start the program. Leave **Args** blank to run without
  parameters. Spaces, quotes and letter case are passed through as entered.
  **[Cancel]**, **[X]** and Escape close the dialog without launching.
- Programs run as separate jobs with no inherited channels. You can continue
  browsing or close QL Files while a launched program runs.
- Right-click a single file and choose **Properties** to see its name, full
  path, size in bytes, QDOS type, available timestamps and executable
  dataspace. **Viewer** and **Editor** show the associated programs.
  **Double-click** shows the action for this file. Close this read-only
  dialog with **[Done]**, **[X]**, Return or Escape.

## Open files in a viewer or editor

To edit `_txt` files with QLvi, click **[Apps]** in the title bar. If you
already have rules, click **[New]**. Enter `_txt` in **Match**, replacing
the suggested `*` if present. Enter the full path to your copy of QLvi
in **Editor**, for example `win1_qlvi`. Leave **Args** blank, click
**Edit** in the **Double-click** row and press Return. Double-click a file
such as `notes_txt` to open it.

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

The hint at the bottom of **[Apps]** shows examples. Enter one pattern per
rule in **Match**. QL Files checks up to 16 rules in this order, ignoring
letter case.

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
program. Only a filename, suffix or type rule can override **Run** for
an executable.

Use **[<]** and **[>]** in the **File associations** title bar to find a
rule. **3/8** means you're editing the third of eight saved rules. **New**
marks an unsaved rule. Each program shares an outline with its **Args** field.
Click a field or use Tab, Up or Down to move between fields. Click **[OK]** or press
Return to save. **[Cancel]**, the dialog's **[X]** and Escape discard edits.
Click **[Remove]** twice to delete a saved rule. If another window changed
the same rule, reopen **[Apps]** to review the current settings.

### Open a file with a different program

When a file opens in a viewer or editor by double-click, the first item
in its right-click menu names the program, for example **Edit With QLVI**
or **View With QLCAT**.

The menu uses the last part of the program path after the final underscore,
ignoring a trailing `_exe`. Long names end in dots. For names that contain
underscores, check **Properties** for the full program path.

Data files offer **Open With...**. Executables offer **Run** and
**Run with Parameters...** instead. You can assign a viewer or editor
to executables using a `#1` rule in **[Apps]**.

**View** and **Edit** follow when configured. Both remain available even
when one is the double-click action. The last five commands are **Cut**,
**Copy**, **Rename**, **Delete** and **Properties**.

For a data file, choose **Open With...** and type the path in **Program**.
Press Tab to move to **Args**, or leave it blank to pass the
full path shown beside **File**. Click **[Next]** to cycle through saved
programs and their arguments. **[Clear]** empties both fields and returns
the caret to **Program**.

Under **Use for**, check the name or suffix and choose how to use the program.

- **Once** opens the file without changing your rules. This is the default.
- **View** saves the program as the viewer and makes View the double-click action.
- **Edit** saves the program as the editor and makes Edit the double-click action.

Press Return or click **[Open]**. QL Files saves a new default only after
the program starts. **[Cancel]**, **[X]** and Escape close the dialog
without launching or saving.

### Edit associations in JSON

You can also edit `config_json` in a text editor. For an installation at
`win1_qlfiles`, the file is `win1_qlfilescfg_config_json`. Back it up first
and avoid changing settings in QL Files while editing the file. Close any
windows running versions before 1.5.12, which can overwrite a malformed file.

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

## Copy and move files and folders

1. Select one or more items, right-click the selection, and choose **Copy**
   or **Cut**. **Cut** leaves the originals in place until you paste.
2. Open the destination in this window or another QL Files window. Right-click
   the path bar or an empty part of the listing and choose **Paste**. You can
   also right-click a Device or Favorite and paste there while staying in the
   current directory.
3. If a destination file already exists, compare **From** (the source) and
   **To** (the existing file). Choose **[Replace]** or **[Skip]** for this
   file. **[Replace All]** and **[Skip All]** apply to this conflict and
   any that follow in the same paste. **[Cancel]**, **[X]** or Escape
   stops the remaining work.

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

If Rename, New Folder, Run or Properties fails, the dialog shows the attempted
name or file and the reason. Click **[Done]** or **[X]**, or press Return or
Escape to close it. Paste and Delete have their own reports.
Navigation, device refresh and settings errors appear in the status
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
