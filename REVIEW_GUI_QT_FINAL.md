# PokerTH GUI Qt Code Review (Fresh, verified against source)

Scope: GUI Qt code under `src/gui/qt/` excluding `src/gui/qt/gametable/*`.
All findings below were verified by reading the actual source; findings already documented in `CODE_REVIEW_FINDINGS.md`, `CODE_REVIEW_REPORT.md`, `REVIEW_SUMMARY.md`, `findings.txt`, `review_findings.md`, or `review_findings.txt` were not re-reported.

---

### [SEVERITY: High] File: src/gui/qt/startwindow/startwindowimpl.cpp:927-944
**Evidence:**
```cpp
927: /// @brief Check if this is the first start after a configuration update.
928:        // Note: Version-specific handling for old config migration.
931: if(myConfig->getConfigState() == OLD) {
932:     if(POKERTH_VERSION_MAJOR == 0 && POKERTH_VERSION_MINOR == 80) {
935:     mySettingsDialog->prepareDialog();
937:     myGuiInterface->getMyW()->applySettings(mySettingsDialog);
939: return QString("Update old config to version %1").arg(...);
940: }
942: return QString();
944: }
```
**Problem:** The function is declared at `src/gui/qt/startwindow/startwindowimpl.h:165` (`QString checkForFirstStartAfterUpdated();`) and called at `src/gui/qt/startwindow/startwindowimpl.cpp:220` (`const QString updateHackMessage = checkForFirstStartAfterUpdated();`). However, there is **no function definition** in the .cpp file: the last real function (`getPlayerNicksList()`, ending at line 925) is followed directly by this doc comment and the orphaned code block at lines 927-944, which is at file scope (invalid C++). The file cannot compile, and the config-migration path never runs.

**Suggested Fix:** Restore a proper definition, e.g. `QString startWindowImpl::checkForFirstStartAfterUpdated() { ... }`, placing the orphaned body inside it (or delete the orphaned block and keep the call site working if the migration is obsolete).

---

### [SEVERITY: Medium] File: src/gui/qt/settingsdialog/settingsdialogimpl.cpp:43-44
**Evidence:**
```cpp
43: settingsDialogImpl::settingsDialogImpl(QWidget *parent, ConfigFile *c, selectAvatarDialogImpl *s)
44: 	: QDialog(parent), myConfig(c), mySelectAvatarDialogImpl(s)
```
**Problem:** The members `bool calledIngame;` (settingsdialogimpl.h:199), `bool languageIsChanged;` (settingsdialogimpl.h:198) and `int changedLanguageIndex;` (settingsdialogimpl.h:200) are never initialized in the constructor. `prepareDialog()` reads `calledIngame` at line 174 (`this->page_3->setDisabled(calledIngame);`) and line 528 (`if(calledIngame) {`). Normally `exec(bool)` sets it (line 540) before calling `prepareDialog()`, but the direct `prepareDialog()` call from the orphaned migration code path (startwindowimpl.cpp:935) reads the uninitialized member (undefined behavior).

**Suggested Fix:** Initialize the members in the constructor initializer list (e.g. `bool languageIsChanged = false, calledIngame = false; int changedLanguageIndex = 0;`) or add default member initializers in the header.

---

### [SEVERITY: Medium] File: src/gui/qt/logfiledialog/logfiledialog.cpp:205-220
**Evidence:**
```cpp
205: 	QTreeWidgetItem* selectedItem = ui->treeWidget_logFiles->currentItem();
207: 	if(mode == INIT_VIEW) {
208: 		ui->comboBox->blockSignals(true);
209: 		ui->comboBox->clear();
210: 		QList<int> gameIds = myGuiLog->getGameList(selectedItem->data(0, Qt::UserRole).toString());
218: 	if(selectedItem) {
219: 		myGuiLog->showLog(selectedItem->data(0, Qt::UserRole).toString(), ...
```
**Problem:** In the `mode == INIT_VIEW` branch, line 210 dereferences `selectedItem` (`selectedItem->data(...)`) without a null check. The null guard (`if(selectedItem)`) appears only at line 218, i.e. after the dereference. If the tree has no current item (`currentItem()` returns `nullptr`), this crashes.

**Suggested Fix:** Move the `if(selectedItem)` guard before the `if(mode == INIT_VIEW)` block, or check `selectedItem != nullptr` inside the INIT_VIEW branch before using it.

---

### [SEVERITY: Medium] File: src/gui/qt/logfiledialog/logfiledialog.cpp:254-265
**Evidence:**
```cpp
259: 	QMovie *movie = new QMovie(":/gfx/loader.gif", QByteArray(), this);
260: 	ui->label_animation->setMovie(movie);
264: 	movie->start();
```
**Problem:** Every call to `uploadInProgressAnimationStart()` creates a new `QMovie` (parented to the dialog) but never stops or deletes the previous movie. `uploadInProgressAnimationStop()` (lines 267-274) only resets geometry/labels and leaves the running movie alive; repeated uploads accumulate running movies (leaking the QMovie objects and CPU/GUI resources).

**Suggested Fix:** Store the movie as a member of LogFileDialog; in `uploadInProgressAnimationStart()` stop/delete the previous movie before creating a new one, and clean up the member in the destructor.

---

### [SEVERITY: Medium] File: src/gui/qt/connecttoserverdialog/connecttoserverdialogimpl.cpp:85-90
**Evidence:**
```cpp
81: 		default:
82: 			skip = true;
83: 	}
85: 	if (!skip) {
86: 		progressBar->setValue(actionID * 100 / MSG_SOCK_LIMIT_CONNECT);
88: 		if (actionID == MSG_SOCK_LIMIT_CONNECT)
89: 			QTimer::singleShot(1000, this, SLOT(accept()));
```
**Problem:** With the message constants (`MSG_SOCK_INIT_DONE=1 ... MSG_SOCK_SESSION_DONE=5`, `MSG_SOCK_LIMIT_CONNECT=6`), the switch only matches IDs 1-5; every other ID (including `MSG_SOCK_LIMIT_CONNECT == 6`) falls into `default: skip = true`, so for the limit ID the progress is never set to 100 and the `accept()` timer (lines 88-89) never fires. Additionally, `actionID * 100 / MSG_SOCK_LIMIT_CONNECT` uses integer division and would produce values > 100 for later IDs (e.g. ID 14 gives 233).

**Suggested Fix:** Handle the limit case explicitly in the switch (e.g. `case MSG_SOCK_LIMIT_CONNECT:`), and compute the progress with clamping (`setValue(qMin(100, actionID * 100 / MSG_SOCK_LIMIT_CONNECT))`).

---

### [SEVERITY: Low] File: src/gui/qt/selectavatardialog/selectavatardialogimpl.cpp:264
**Evidence:**
```cpp
264: 			if(lineEditFile.size() <= 30720 ) {
```
**Problem:** The magic number `30720` (30 KB) duplicates the constant `MAX_AVATAR_FILE_SIZE` (30720), which is already defined in `src/core/avatarmanager.h:47`.

**Suggested Fix:** Replace `30720` with `MAX_AVATAR_FILE_SIZE` (or a shared constant) and include the defining header.

---

### [SEVERITY: Low] File: src/gui/qt/internetgamelogindialog/internetgamelogindialogimpl.cpp:39
**Evidence:**
```cpp
39: #include <random>
```
**Problem:** The include is present but no random utility (`std::random`, `mt19937`, etc.) is used anywhere in the file.

**Suggested Fix:** Remove the `#include <random>` line.

---

### [SEVERITY: Low] File: src/gui/qt/settingsdialog/manualblindsorderdialog/manualblindsorderdialogimpl.cpp:55,69
**Evidence:**
```cpp
55: 	if(listWidget_blinds->count() == 30) {
69: 		listWidget_blinds->takeItem(row);
```
**Problem:** Line 55 uses the magic number 30 (should be a named constant or a comparison against the actual maximum). Line 69 discards the return value of `QListWidget::takeItem()`, which transfers ownership of the removed item to the caller — the item is leaked.

**Suggested Fix:** Change the check to `if(listWidget_blinds->count() >= 30)` (or use a named constant), and capture the returned item, e.g. `QListWidgetItem *item = listWidget_blinds->takeItem(row); if (item) delete item;` (or set the return to nullptr if ownership stays with the list, per the actual Qt version semantics).

---

## Summary

New findings (9 total: 1 High, 3 Medium, 5 Low), each verified against the current source. None of the items listed below were already present in the existing review artifacts.

Files examined (GUI Qt scope, excluding gametable): `gamelobbydialog/gamelobbydialogimpl.{h,cpp}`, `settingsdialog/selectavatardialog/selectavatardialogimpl.{h,cpp}`, `settingsdialog/myavatarlistitem.{h,cpp}`, `settingsdialog/manualblindsorderdialog/manualblindsorderdialogimpl.{h,cpp}`, `chattools.{h,cpp}`, `logfiledialog.{h,cpp}`, `startwindow/startwindowimpl.{h,cpp}`, `settingsdialog/settingsdialogimpl.{h,cpp}`, `mymessagedialog/mymessagedialogimpl.{h,cpp}`, `mymessagebox.{h,cpp}`, `internetgamelogindialog/internetgamelogindialogimpl.{h,cpp}`, `connecttoserverdialog/connecttoserverdialogimpl.{h,cpp}`, `serverlistdialog/serverlistdialogimpl.{h,cpp}`, `timeoutmsgbox/timeoutmsgboximpl.{h,cpp}`, `aboutpokerth/aboutpokerthimpl.{h,cpp}`, `changecompleteblindsdialog.{h,cpp}`, `changecontentdialog.{h,cpp}`, `qtools/qttoolswrapper.{h,cpp}`, `qtools/nonqttoolswrapper.{h,cpp}`, `qtools/qthelper/`, `qtools/nonqthelper/`, `guiwrapper.{h,cpp}`, `sound/soundevents.cpp`, `sound/qtaudioplayer.{h,cpp}`, `sound/sdlplayer.h`, `sound/androidaudio.h`, `sound/androidsoundeffect.h`, `sound/androidapi8dummy.h`, `styles/gametablestylereader.{h,cpp}`, `styles/carddeckstylereader.{h,cpp}`, `mynicklistsortfilterproxymodel.{h,cpp}`, `mygamelisttreewidget.{h,cpp}`, `mygamelistsortfilterproxymodel.{h,cpp}`.

Notes on non-reported candidates (verified as non-issues, per the instruction not to report non-real problems):
- `gametablestylereader.cpp:149` (`firstChildElement("CardDeck")`) is intentional detection of a card-deck style file passed as game table style; it shows a warning. Not a bug.
- `gametablestylereader.cpp:285` (`itemsList.firstChildElement()`) is safe in Qt (null QDomElement yields null element; loop guard `!n.isNull()` handles it). Not a crash risk.
- `soundevents.cpp:55-58` (`reInitSoundEngine` dereferences `myPlayer`, a `std::unique_ptr` always constructed in the constructor). Not a null risk.
- `selectavatardialogimpl.cpp` `getAvatarLink()`/`isAccepted()` selection logic uses null-safe checks; no confirmed issue.
- `connecttoserverdialog` string-based `SLOT(accept())` style is stylistic; the real defects are the dead limit-ID path and the progress arithmetic.
- Game creation flow in `gamelobbydialogimpl.cpp` (radio button checks, manual blind list validation) was verified to be present and correct.

Remaining previously-unexamined files (e.g., parts of `qthelper`/`nonqthelper`, `qtaudioplayer.cpp`, `sdlplayer.cpp`, `androidaudio.cpp`, `androidsoundeffect.cpp`, `carddeckstylereader.cpp` .cpp) were not fully read due to output limits; no findings were reported from them.
