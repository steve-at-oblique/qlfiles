# QL Files

QL Files is a graphical file manager for the Sinclair QL. Browse drives,
navigate through folders, and pin frequently used locations in Favorites.
The listing shows filename, size in bytes, and modified date, with folders
grouped before files. The default window is 640 × 480 pixels where the
display allows it.

## Requirements

- A Sinclair QL or emulator running SMSQ/E with the Pointer Environment.
- A mouse and a display of at least 324 × 110 pixels.
- A directory device configured in SMSQ/E. Configure your drives and any
  remote server in the operating environment before opening them in QL Files.

## Install and start

Place `qlfiles_project` on a device your QL can access. Preserve its QDOS
executable metadata if you transfer it to another device. For example, with
QLbits installed and the distribution directory exposed as `SNL1_`:

```basic
CP "snl1_qlfiles_project win1_qlfiles_project"
EX win1_qlfiles_project
```

You can also use `EX` directly on an accessible device that recognizes the
executable header. The title bar shows the installed version.

## Browse directories

1. Click a device such as `WIN1_` or `SNL2_` in **Devices**, or click a
   saved location in **Favorites**. The sidebar highlights the Favorite or
   drive you clicked. Back and Forward restore the highlight with the location.
2. Double-click a row marked **[D]** to enter that folder. Click **^** to go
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
`DEV_USE 1,"SNL2_"` in SuperBASIC. Click **[R]** or press **F5** to check for new
devices or mappings and reload shared preferences. The **DEV1_** row opens
the mapped directory and the path bar shows the actual location.

The status bar shows folder and file counts. If opening another location
fails, the status bar shows its QDOS error code and the previous listing stays
visible. A disconnected device can take time to report its error. Missing
dates display as a dash, and unknown sizes as a question mark.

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
- Drag the vertical divider to adjust the sidebar width.

On launch QL Files creates the `qlfilescfg_` settings subdirectory beside
the executable and writes an empty `config_json` if needed. For example,
`EX win1_qlfiles_project` uses `win1_qlfilescfg_config_json`, and
`EX win1_apps_qlfiles_project` uses `win1_apps_qlfilescfg_config_json`.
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
- Check the item count before confirming deletion. Files and empty folders
  can be deleted. The report shows **Folder is not empty.** for a
  folder that still contains files or subfolders. Each report includes the
  name of the failed item. Use **Next** to move through the errors.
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

## Error messages

Delete, Rename, and New Folder show errors in a dialog. Navigation, device
refresh, and settings errors appear in the status bar. The app displays
these messages for common QDOS errors and shows the code for other errors.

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
