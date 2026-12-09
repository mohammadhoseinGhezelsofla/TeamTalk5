# Classic ← Qt feature parity checklist

Branch: `classic-parity`. Source: `ChangeLog.txt` "Default Qt Client" entries from 5.8.1 (2021/09) to 5.23 (2026/10).

Classic's last feature shared with Qt: `19bde8ab6` (WASAPI loopback, 2022-02-09). Classic's last changelog section: 5.9.1.

## How to use

- Work top to bottom (oldest Qt version first). One Classic commit per item (or per tightly coupled group).
- Commit message: `Classic: <feature> (port of Qt <hash>, ChangeLog Q###)`.
- Build Classic (MSVC) after every commit; add new strings to `lng_classic` English file.
- Tick the box when ported. If an item turns out to be already present or not applicable, move it to the bottom table with a note.
- Statuses and commit hashes come from an automated first pass: re-verify each item against the Qt diff before porting. `?` = Qt commit not found yet.

## Decisions (2026-12-09)

- `chosen`: new feature or UI change that the user approved.
- `auto`: behaviour-only change (TTS text, shortcut, .tt handling...), ported without asking.
- Declined items are listed in "Declined by user" below and are not ported.
- Behaviour that Qt makes configurable, or that changes how Classic acts today, gets a checkbox option in Preferences (default = Classic's current behaviour unless Qt's default is clearly better).

## Summary

| Status | Meaning | Count |
|---|---|---|
| PORT | Missing in Classic — to port | 139 |
| PARTIAL | Partly in Classic — finish it | 19 |
| HAS | Already in Classic | 47 |
| FIX-QT | Qt-only bug fix | 47 |
| NA | Not applicable (macOS/Linux/Qt toolkit/library) | 71 |

To do: 158 items — effort S: 106, M: 43, L: 9.

## To port


### 5.8.1

- [x] **Q313** `chosen` [S] Last modification date shown on user accounts  
  Qt: `c55c80e37 e529d2ffa` — UserAccountsDlg shows no szLastModified (TTMessage UserAccount) ; add to account list/properties
- [x] **Q311** `chosen` [S] In Files-tab, press enter on a file to download it  
  Qt: `2739053d0` — FilesTab.cpp has no Enter/NM_RETURN handler; add to trigger ID_CHANNELS_DOWNLOADFILE
- [x] **Q309** `chosen` [S] **(partial)** Press Ctrl+C in online users dialog now copy user information to clipboard  
  Qt: `fdaaa7ed5` — OnlineUsersDlg has Copy User Information context menu (ID_POPUP_COPYUSERINFORMATION) but no Ctrl+C key shortcut in its accelerator/PreTranslateMessage
- [x] **Q306** `auto` [S] **(partial)** Ctrl+Alt+G to hear information on current channel  
  Qt: `60f7b33c4` — ID_CHANNELINFO_SPEAKCHANNELINFO menu item exists but has no Ctrl+Alt+G accelerator in IDR_ACCELERATOR2
- [x] **Q303** `chosen` [S] New option in Display-tab to automatically expand all channels in channels tree  
  Qt: `7ad09f498` — CSessionTreeCtrl::ExpandAll exists but is never called; add checkbox in WindowPage and call after channel updates
- [x] **Q302** `chosen` [M] **(partial)** New option in Display-tab to configure which events should be displayed in chat history  
  Qt: `59e05c825` — Classic only has Show logged in/out checkbox (WindowPage IDC_CHECK_LOGGEDINOUT); missing per-event selection for what goes in chat/status history
- [x] **Q300** `chosen` [S] **(partial)** Ability to specify nickname for each server  
  Qt: `2f6e40fab` — HostEntry has szNickname (ClientXML.h) used for .tt files only; HostManagerDlg has no nickname field
- [x] **Q299** `chosen` [S] Ability to delete items from Stream Media File dialog  
  Qt: `2c1c54342` — StreamMediaDlg has no delete button for recent files combobox (IDC_COMBO_FILENAME); add button and remove entry from ClientXML media file list
- [x] **Q298** `chosen` [M] Create a folder in Sounds-folder to create your own Sound Pack  
  Qt: `cbb57e371 0757ecad6` — Sound packs: scan Sounds subfolders and add pack selector to SoundEventsPage; no sound pack concept in Classic

### 5.8.2

- [x] **Q294** `auto` [S] Global keyboard shortcut to enable/disable master volume now emits sound and Text-To-Speech message  
  Qt: `c36c7e00b` — HOTKEY_MUTEALL case in TeamTalkDlg.cpp:2426 only toggles mute; reuse OnUsersMuteVoiceall logic (TTS message plus SOUNDEVENT_ENABLE/DISABLE_MUTE_ALL)
- [x] **Q293** `chosen` [M] Option in Display-tab to check updates for new beta versions  
  Qt: `450266846 b82a7c23e f6e0c7a0c f1fceeab9` — Add beta-updates checkbox in WindowPage and pass beta flag in URL_APPUPDATE (AppInfo.h) plus server-side response handling in TeamTalkDlg update check
- [x] **Q286** `chosen` [S] **(partial)** Option in Display-tab to choose the behavior of double-click/activate on a channel  
  Qt: `3a69ea855` — Classic only has GetJoinDoubleClick boolean (WindowPage m_bDBClickJoin); missing choice of other activate actions (e.g. view info/none)
- [x] **Q285** `chosen` [M] Option to keep disconnected users in Online Users dialog  
  Qt: `bdee4b439` — Keep logged-out users in OnlineUsersDlg (mark as offline) instead of removing on CLIENTEVENT_CMD_USER_LOGGEDOUT; add setting in WindowPage
- [x] **Q283** `auto` [M] Press Shift+Enter now inserts a new line in channel chat  
  Qt: `eff611f8c` — Classic chat input IDC_EDIT_CHANMESSAGE (TeamTalk.rc IDD_TAB_CHAT) is single-line ES_AUTOHSCROLL and Enter sends; would need multiline edit plus Shift+Enter handling in ChatTab.cpp

### 5.8.3

- [x] **Q272** `auto` [S] Server name used in file name when recording root channel conversation to disk  
  Qt: `eb1fca799` — Classic recording of root channel (TT_SetUserMediaStorageDir paths in TeamTalkDlg.cpp ~5410) does not use server name; adjust file naming
- [x] **Q271** `chosen` [S] **(partial)** More specific error messages are displayed when issuing server commands  
  Qt: `b29718788` — Classic CMDERR switch in TeamTalkDlg.cpp covers most codes but lacks CMDERR_CHANNEL_CANNOT_BE_HIDDEN and PROTOCOL_INCOMPATIBLE messages
- [x] **Q269** `chosen` [M] Setup keyboard shortcut in Preferences dialog to reinitialize sound devices  
  Qt: `765994974` — Add configurable hotkey to call InitSound() (TeamTalkDlg.cpp:6537); add to hotkey set and key config UI
- [x] **Q268** `chosen` [M] Client-menu now has "Sound Configuration"-submenu to quickly change sound devices  
  Qt: `47001eb66` — Add Sound Configuration submenu to Client menu in TeamTalk.rc to switch in/out devices (only via Preferences SoundSysPage today)
- [x] **Q265** `auto` [S] Status message is triggered if unable to transmit  
  Qt: `a82acd494 5a55034f0` — Classic only reports rights changes (IDS_NOLONGERTRANSMIT); add status text when voice/video/media/chanmsg TX is attempted without permission
- [x] **Q264** `auto` [M] Text-to-speech event when a remote user is typing in private chat  
  Qt: `466a58479` — Classic has no typing notification at all; add typing event handling in MessageDlg and speak it
- [x] **Q263** `chosen` [S] "Enable Text-To-Speech events" has moved to a new submenu named "Notifications" in "Me" menu  
  Qt: `?` — Restructure Me menu in TeamTalk.rc: move TTS toggle (ID_ME_USESPEECHONEVENTS) into Notifications submenu; depends on other notification items
- [x] **Q262** `chosen` [S] Menu item to enable/disable all sound events  
  Qt: `95ec06756 866811fdd` — Add Me menu toggle to enable/disable all sound events (settings flag checked in PlaySoundEvent); only per-event config in SoundEventsPage today

### 5.9

- [x] **Q260** `chosen` [S] Fixed ability to send empty broadcast messages  
  Qt: `cdf3888ad` — Classic OnServerBroadcastmessage (TeamTalkDlg.cpp:6752) sends without checking empty text; add IsEmpty check
- [x] **Q256** `auto` [S] **(partial)** TTS event when an user set Question Mode  
  Qt: `c76166bd5` — Classic plays SOUNDEVENT_USER_QUESTIONMODE sound (TeamTalkDlg.cpp:1491) but no spoken/status text; add AddStatusText when user sets question mode
- [x] **Q255** `auto` [S] Shortcut to toggle Question Mode  
  Qt: `c76166bd5` — Add accelerator/menu item toggling STATUSMODE_QUESTION in Me menu (TeamTalk.rc); only status dialog radio exists (IDC_RADIO_QUESTION)
- [x] **Q253** `auto` [M] **(partial)** Text messages can exceed 512 characters  
  Qt: `f4e9e2c67 84d479eb4` — Classic only shows a limit-exceeded alert (TT_STRLEN) in TeamTalkDlg.cpp and gui/MessageDlg.cpp; missing splitting long text into multiple messages (bMore)
- [x] **Q252** `chosen` [M] Restore window position and size in commonly used dialogs  
  Qt: `c080918a2` — Only main window placement is saved in Classic (ClientXML SetWindowPlacement); add save/restore for common dialogs
- [x] **Q247** `chosen` [M] Context menu to sort list in "User Accounts" dialog, "Connect to a Server" dialog, and files list of main window  
  Qt: `8bb252e22 8b37aa513 238448fd9 ce5215acc be7fc1b1f 8ee6be279` — Add sort options (and persisted sort) to HostManager list, user accounts list and CFilesListCtrl; none sort today
- [x] **Q246** `chosen` [S] Added "Hear Myself" menu item to "Me" menu  
  Qt: `9605f7cd1` — Add Hear Myself item to Me menu in TeamTalk.rc/TeamTalkDlg.cpp; toggle subscription to own voice (TT_DoSubscribe self); no equivalent present
- [x] **Q244** `chosen` [M] Modify server logging events from "Server Properties" dialog  
  Qt: `76c0ceb2d` — Add server log event checkboxes (uServerLogEvents) to CServerPropertiesDlg (gui/ServerPropertiesDlg.cpp); none present
- [x] **Q243** `chosen` [M] Duration for voice transfer can now be set on "No Interruptions" channels  
  Qt: `2bdd8b12d` — Add queue delay (nTransmitUsersQueueDelayMSec) edit to CChannelDlg (gui/ChannelDlg.cpp); no such field exists today
- [x] **Q241** `chosen` [M] Publish private TeamTalk server on server list in "Connect to a Server" dialog  
  Qt: `73fab1315 1fb864841 9928d836e` — Add unofficial/private servers checkbox and parse server type in CHostManagerDlg; publishing requires #teamtalkpublish# in server name (server-side config)
- [x] **Q240** `chosen` [M] See "Message of the Day" of servers as tooltip in "Connect to a Server" dialog  
  Qt: `e1778f350` — Show MOTD of public server as tooltip/accessible hint in CHostManagerDlg list (no MOTD handling there today)
- [x] **Q239** `chosen` [M] See location/country of servers in "Connect to a Server" dialog  
  Qt: `e1778f350 1c3276eef` — Add country column or hint to public servers in CHostManagerDlg (parse country attr from server list XML)
- [x] **Q238** `chosen` [M] See number of active users on servers in "Connect to a Server" dialog  
  Qt: `cfe401376 1c3276eef` — Classic CHostManagerDlg (gui/HostManagerDlg.cpp) only lists public servers from XML by name; add users-count column/text from server list XML (usercount attr)

### 5.10

- [x] **Q235** `chosen` [M] Relay other user's voice stream or media file stream as own microphone input  
  Qt: `16f69991e a1a6b2b34 e5a461687` — Add Advanced menu item to relay selected user's voice/media stream as own mic input in TeamTalkDlg.cpp (TT_EnableAudioBlockEvent plus TT_InsertAudioBlock or TT_StartStreaming); no relay code in Classic.
- [x] **Q230** `chosen` [S] Option in "Client menu" to speak client statistics  
  Qt: `c4292fb6f 739c73acf` — Add Client menu item to speak/show client statistics (TT_GetClientStatistics already used at TeamTalkDlg.cpp:4713).
- [x] **Q229** `chosen` [S] Ask to create storage folder for audio files, channel and private messages if does not exist  
  Qt: `2b5074cd0` — MediaStorageDlg.cpp folders chosen via BrowseForFolder only; add prompt to create missing folder (CreateDirectory) when storage starts.
- [x] **Q228** `chosen` [S] 🎤 emoji and "Talking" not display for ourself if can't transmit in classroom channel  
  Qt: `c8bd2d75d` — SessionTreeCtrl.cpp talking icon/state for self should not show talking when user cannot transmit in classroom channel.
- [x] **Q227** `chosen` [M] Ability to create a tt:// link to share channel  
  Qt: `b87688839 afb95738b 9a22e3112` — Add "Generate tt:// link" menu item for a channel in TeamTalkDlg.cpp (TTURL defined in AppInfo.h; only parsing exists), copy to clipboard.
- [x] **Q225** `chosen` [S] Option to show server list on startup  
  Qt: `e9a1dc078` — Add option (ClientXML + General/Client page) to open CHostManagerDlg (OnFileHostmanager) at startup instead of only autoconnecting to latest (TeamTalkDlg.cpp ~2808).

### 5.11

- [x] **Q221** `chosen` [S] Use "Delete" key to delete server and user accounts in "Connect to a Server" and "User Accounts" dialog  
  Qt: `729435aae` — Handle VK_DELETE in HostManagerDlg listbox and UserAccountsDlg account listbox to trigger remove/delete.
- [x] **Q220** `auto` [S] New profile now starts with blank settings  
  Qt: `45f63d2ee` — TeamTalkDlg.cpp new profile uses CopyFile of old ini; change to start from blank settings (keep profile name).
- [x] **Q218** `chosen` [S] Status bar and TTS event when changing subscription  
  Qt: `4e53161e0` — SubscribeToggle in TeamTalkDlg.cpp gives no status text or TTS event; add AddStatusText + TTS_SUBSCRIPTIONS speak.
- [x] **Q215** `chosen` [S] Ability to connect to latest host in new profile  
  Qt: `5b9e6f7ac` — New profile in TeamTalkDlg.cpp copies old ini; also set auto-connect/latest host so new instance connects to last host.
- [x] **Q214** `chosen` [S] **(partial)** Ability to start new client instance using the same profile  
  Qt: `12dcd8bc5` — Classic has ID_CLIENT_NEWCLIENTINSTANCE with profile list (TeamTalkDlg.cpp ~7224) but no direct launch of new instance with the current profile.
- [x] **Q213** `chosen` [S] Ability to see input and output device informations using tab key in "Preferences" dialog  
  Qt: `26daad240` — SoundSysPage.cpp lacks device info (channels/sample rates); add read-only edit/labels for selected input/output device in CSoundSysPage.
- [x] **Q212** `auto` [S] Text-To-Speech message when trying to reconnect to server  
  Qt: `6e703a787` — Add TTS/status text event when auto-reconnect starts (ClientPage m_bReconnect logic in TeamTalkDlg.cpp).
- [x] **Q209** `chosen` [S] "Entry name" is now default file name for saving .tt file in "Generate .tt File" dialog  
  Qt: `0e2fc3032` — CGenerateTTFileDlg save dialog should default file name to the host entry name.
- [x] **Q207** `chosen` [S] See OS used by client in "User Information" dialog  
  Qt: `c80a6c5fc 0ab43d57c` — Classic sends plain client name in TT_DoLoginEx (TeamTalkDlg.cpp:295) and UserInfoDlg shows only client name/version; append OS string (e.g. "TeamTalk5Classic (Windows)").

### 5.12

- [x] **Q199** `auto` [S] Fixed "Channel silent" sound event played out of channel  
  Qt: `dd71e63f9` — TeamTalkDlg.cpp:2154 plays SOUNDEVENT_CHANNEL_SILENT whenever m_Talking empty; guard to only when user is in a channel.
- [x] **Q196** `chosen` [S] Press a printable character on history field on "Text Message" dialog or main window now switches to new message field  
  Qt: `450c86ee8` — In CMessageDlg handle WM_CHAR on history control (and main window text view) to move focus to m_richMessage and insert the char.
- [x] **Q193** `chosen` [S] Text message window is not automatically focused anymore  
  Qt: `c5148c988 abe81e8d5` — CMessageDlg (MessageDlg.cpp:158) always SetFocus on message field when opened; only focus if main window active / do not steal focus.
- [x] **Q191** `auto` [S] Text-To-Speech events when voice activation and Push-To-Talk enabled/disabled  
  Qt: `60d990b8b` — TTS tree in TextToSpeechPage.cpp has no vox/PTT toggled events; add TTS_ flags and speak from vox/PTT toggle handlers in TeamTalkDlg.cpp.
- [x] **Q190** `auto` [S] Sound event when intercepted  
  Qt: `7c2eef196` — No intercept sound events in SoundEventsPage.cpp/ClientXML; add SOUNDEVENT_ flag, default wav, and play from TeamTalkDlg intercept handlers.
- [x] **Q188** `chosen` [S] Option in "Change status" dialog to display file name as status message when streaming  
  Qt: `5e13c2908` — Add checkbox to CChangeStatusDlg and use file name as nStatusMode message when streaming (TeamTalkDlg.cpp ~455 sets STATUSMODE_STREAM_MEDIAFILE without file name option).
- [x] **Q187** `chosen` [S] Option to change status message when idle  
  Qt: `dcdc60a36` — Add idle status-message option in ClientXML + Preferences General page (CGeneralPage) and apply on idle timer in TeamTalkDlg.cpp (~line 4750 where m_bIdledOut is handled).

### 5.13

- [x] **Q178** `chosen` [S] "Show MOTD variables" checked by default in server properties dialog  
  Qt: `b003ee6d4` — ServerPropertiesDlg IDC_CHECK_SHOWMOTD default state; set checked by default.
- [x] **Q177** `auto` [S] CTRL+G on a channel now also returns user count  
  Qt: `2e319c392` — Classic Ctrl+G channel speech (TeamTalkDlg.cpp ~7060) lacks user count; add.
- [x] **Q176** `chosen` [S] **(partial)** Separate count on users in channel and subchannel on channel tree  
  Qt: `ede243b81,18c9f51d6` — SessionTreeCtrl.cpp ~1047 shows single count (adds subchannels only when collapsed); add 'n/m' own/sub counts option.
- [x] **Q175** `chosen` [S] Ability to show password in server list dialog  
  Qt: `331ad5df4` — Add 'show password' checkbox in HostManagerDlg toggling EM_SETPASSWORDCHAR on IDC_EDIT_PASSWORD.
- [x] **Q174** `auto` [S] File size is now converted to KBytes/MBytes/GBytes (Qt 5.10 and later)  
  Qt: `?` — FilesTab.cpp AddFile shows only '%u KB'; format as KB/MB/GB.
- [x] **Q173** `chosen` [S] Option to choose if Text-to-Speech events should be sent using Speech, Braille, or both Speech and Braille (only on Windows with Tolk)   (compiled and linked with ENABLE_PRISM against Prism v0.17.1, 2026-12-09)
  Qt: `99f9428f8` — Classic uses Prism backend (Helper.cpp AddTextToSpeechMessage); add Speech/Braille/both setting if Prism exposes braille output. Unsure of Prism capability.
- [x] **Q172** `auto` [S] Text-to-Speech event for voice transmission toggled also emited when using global hotkey  
  Qt: `1aac5c85c` — Emit AddTextToSpeechMessage when voice activation toggled via global hotkey (TeamTalkDlg.cpp ~2396-2405); sound events exist but no TTS.
- [x] **Q171** `auto` [S] Text-to-Speech event when disconnect from server now includes server name  
  Qt: `9056f85ab` — Disconnect TTS text (TeamTalkDlg.cpp ~1019 IDS_CONLOST) lacks server name; add if desired.
- [x] **Q170** `auto` [S] Text-to-Speech event on video transmission and desktop sharing toggled  
  Qt: `8ee11613a,5e9fec3ef` — No TTS flags for video/desktop transmit toggle in TeamTalkBase.h TTS enum; add flags, TextToSpeechPage entries and AddTextToSpeechMessage calls.
- [x] **Q169** `chosen` [M] Filter servers by name or number of users in "Server List Dialog"  
  Qt: `908628127,575c69797` — HostManagerDlg has no filter; add filter edit/combo for name and user count (needs list of servers incl. user counts).
- [x] **Q168** `chosen` [S] Confirmation before auto kick and kick and ban  
  Qt: `b2a703e38` — Classic OnUsersKickandban/kick handlers (TeamTalkDlg.cpp ~4160-4177) call TT_DoKickUser/TT_DoBanUser with no confirmation; add MessageBox.
- [x] **Q166** `auto` [S] Sound event when interception stopped  
  Qt: `bad0f0ba5` — Add SOUNDEVENT for interception stopped in TeamTalkBase.h, SoundEventsPage tree and TeamTalkDlg subscription-change handler.
- [x] **Q162** `auto` [M] Reinitialize sound devices if active sound device is removed using WASAPI sound system  
  Qt: `?` — Classic has no sound device-removal handling (only manual Refresh in SoundSysPage); restart sound system on device removal for WASAPI. Qt commit not located.

### 5.14

- [x] **Q158** `chosen` [M] Ability to specify max duration of voice and media file streams (time out timer) in "Channel" dialog  
  Qt: `b895e8724,dc072b7b0,2197f28ea` — ChannelDlg.cpp has no time-out fields; add voice/mediafile TOT edits mapped to Channel.nTimeOutTimerVoiceMSec/MediaFileMSec.
- [x] **Q156** `chosen` [S] Selected communication sound device is now default in Windows  
  Qt: `6c0ea2aab` — Qt chooses Windows default communication device; Classic uses TT_GetDefaultSoundDevices (Helper.cpp:511-525) - verify/choose communication device. Unsure.
- [x] **Q154** `chosen` [M] Official and unofficial servers can automatically provide certificates in .tt files and published servers  
  Qt: `4ab95021a` — Parse CA/client cert/key from .tt files (ClientXML.cpp host entry read) and published servers; depends on Q151.
- [x] **Q153** `chosen` [M] Generate .tt files with Certificate Authority (CA) certificate, client certificate and private key  
  Qt: `4ab95021a,60fb473e1` — GenerateTTFileDlg.cpp and ClientXML .tt writer lack CA/client cert/key elements; add.
- [x] **Q152** `chosen` [M] Setup server verification in "Connect to a Server" dialog  
  Qt: `60fb473e1,bd22f91dc` — Add CA cert/client cert/private key fields or dialog to HostManagerDlg (only IDC_CHECK_ENCRYPTED today) and HostEntry storage in ClientXML.
- [x] **Q151** `chosen` [L] Support for verifying authenticity of encrypted TeamTalk servers using certificates  
  Qt: `60fb473e1,4ab95021a,2456c6520` — Classic has no CA/client-cert handling (no TT_SetEncryptionContext use, only bEncrypted flag); need encryption context plumbing and verify-peer logic.

### 5.15

- [x] **Q148** `auto` [S] Fixed files count not announced for non admin users when pressing CTRL+G on non current channel  
  Qt: `776b2859c` — Classic Ctrl+G on channel (OnUserinfoSpeakuserinfo) speaks no files count at all; add files count (admins or own channel only).
- [x] **Q146** `auto` [S] Label of files list now includes channel path  
  Qt: `9e0efc945` — Files tab/list accessible name is static IDS_FILESLISTLAB (FilesTab.cpp:185); append current channel path.
- [x] **Q144** `chosen` [M] Option in Display-tab to disable user and channel icons  
  Qt: `d9beb10b4` — Add option to WindowPage and make SessionTreeCtrl skip user/channel icons (image list indices).
- [x] **Q142** `chosen` [S] **(partial)** Kick/Ban From Server now in context menu of Online Users dialog  
  Qt: `9f256ae40` — OnlineUsersDlg popup has Kick (channel only, ID_POPUP_KICK) and Kick and Ban; add 'Kick From Server' item.
- [x] **Q141** `chosen` [M] Pressing Enter in text box of "Banned Users" dialog will add new ban  
  Qt: `cf6df6625` — Depends on adding the text box in BannedDlg (Q140); Enter adds ban via TT_DoBan.
- [x] **Q140** `chosen` [M] Username or IP-address of current selection is shown in text box in "Banned Users" dialog  
  Qt: `c3d251b72` — Classic BannedDlg has no text box; add edit field filled from selection (BannedDlg.cpp/TeamTalk.rc).
- [x] **Q138** `chosen` [S] Username of user creating a ban is visible in "Banned Users" dialog  
  Qt: `814d502da,2843b441a` — BannedUser.szOwner not shown in BannedDlg.cpp Update() list strings; add it.
- [x] **Q137** `chosen` [S] **(partial)** Support for banning IP-address as subnet, e.g. 192.168.0.0/24 or 2a02:09b0:402b:eed8::/63  
  Qt: `844e775d4,a27192b60,f7120b369` — Library supports subnets; Classic BanTypeDlg takes free-text IP but offline-ban/online-user paths use plain IPs; verify input accepted and display.
- [x] **Q136** `chosen` [S] Support for 320 KBit MP3 recording (Windows only)  
  Qt: `31b438ab7` — MediaStorageDlg.cpp lists MP3 16/32/64/128 only (no AFF_MP3_320KBIT_FORMAT); add entry and string, handle in TeamTalkDlg.cpp ~5446 file-extension switch.
- [x] **Q133** `chosen` [S] User right to prevent channel text messages  
  Qt: `33ae858c8` — Add 'channel text message' right checkbox to UserAccountsDlg for USERRIGHT_TEXTMESSAGE_CHANNEL; not present.
- [x] **Q132** `chosen` [S] User right to prevent private text messages  
  Qt: `f0ac9828c` — Add 'private text message' right checkbox to UserAccountsDlg (TeamTalk.rc + USERRIGHT_TEXTMESSAGE_USER handling in OnOK/UpdateRights); only TEXTMESSAGE_BROADCAST is handled now.

### 5.16

- [x] **Q122** `chosen` [S] Option to show channel topic in channel list  
  Qt: `ca8966851` — Add option in WindowPage and append chan.szTopic in CSessionTreeCtrl channel label (SessionTreeCtrl.cpp ~1060); no topic handling there now.
- [x] **Q121** `chosen` [S] Option to announce server name on some server related Text-To-Speech events  
  Qt: `a3c6912d4,0f2be715d` — Add setting and TTS-event checkbox; include server name in AddTextToSpeechMessage strings for server events (TeamTalkDlg.cpp CLIENTEVENT_CON_* handlers).
- [x] **Q120** `chosen` [S] Option to show server's message of the day in a welcome dialog box  
  Qt: `57fae9049` — Classic only prints MOTD in chat (ChatRichEditCtrl::SetServerInfo); add Preferences option (Window/General page) and MessageBox on login.
- [x] **Q119** `chosen` [S] Dates and times are now formatted in user locale on "User accounts" dialog and main window's files tab  
  Qt: `10be5ae2e` — Classic shows raw server strings (FilesTab.cpp AddFile szUploadTime, UserAccounts, BannedDlg szBanTime); parse and format with GetDateFormat/GetTimeFormat.

### 5.17

- [x] **Q114** `chosen` [S] Locale date time in "Banned Users" dialog  
  Qt: `?` — BannedDlg shows ban time raw (szBanTime); convert to locale date format.
- [x] **Q113** `chosen` [S] Locale date time now also use in "About" dialog  
  Qt: `5a8df1b87 3435ee753` — AboutBox compile date/time use fixed format; use locale format.
- [x] **Q112** `chosen` [S] Locale file size now also use in "File Transfer" dialog  
  Qt: `975a8191f` — FileTransferDlg uses raw KBytes; use locale formatted size (see Q054).
- [x] **Q111** `auto` [S] **(partial)** System language used by default  
  Qt: `dd4412ab5 c53c9c6d9` — Classic has Languages.cpp and IDC_COMBO_LANGUAGE but uses file-based selection; default to system language at first start.
- [x] **Q110** `chosen` [S] Transfer progress bar in "File Transfer" dialog can now get focus  
  Qt: `368f63391` — File Transfer progress focusable in FileTransferDlg.
- [x] **Q109** `chosen` [S] "Voice level" progress bar in Main Window can now get focus  
  Qt: `368f63391` — Voice level progress bar focusable in main window; set WS_TABSTOP in TeamTalk.rc.
- [x] **Q108** `chosen` [S] Only show available info in "User Info" dialog  
  Qt: `00ffd9196` — Hide unavailable fields in Classic UserInfoDlg.
- [x] **Q107** `chosen` [S] Optional sound event for user typing private message  
  Qt: `f8cf21ca7` — Classic has TT_INTCMD_TYPING_TEXT in TeamTalkBase.h; check sound event for user typing private message.
- [x] **Q106** `chosen` [S] Removed option "Announce server name" from Text-To-Speech options, use customizable messages instead  
  Qt: `f79a760ab` — Depends on Q090; Classic has no Announce server name option to remove, so low priority.
- [x] **Q105** `auto` [S] Reset label of files list when disconnected from server  
  Qt: `bbdafc0b9` — Reset files tab label/state on disconnect in FilesTab/TeamTalkDlg; check Classic behaviour.
- [x] **Q101** `chosen` [M] **(partial)** Support for Import/Export entire Server List in "Connect to a Server" dialog  
  Qt: `a55e3ee7e` — Classic HostManagerDlg imports a single .tt file (OnBnClickedButtonImportttile); no export/import of the entire list.
- [x] **Q100** `chosen` [M] Single dialog to enter username and password on login error and channel share  
  Qt: `?` — Combined username/password dialog for login error and channel share; Classic prompts separately.
- [x] **Q099** `chosen` [S] **(partial)** Ability to pause Media File streams  
  Qt: `a1e3dbb92 0d3802025 cd3c1305c` — Classic StreamMediaDlg pauses locally on Stop button (m_mfp.bPaused) but has no separate pause/resume and no paused status emoji.
- [x] **Q098** `chosen` [S] Ability to show password on login error, channel password, channel operator password, and channel share  
  Qt: `?` — Classic password edits are not show-able (ES_PASSWORD only in login); add show password checkbox to login error/channel pwd dialogs.
- [x] **Q097** `chosen` [M] Ability to search by IP or username in "Banned Users" dialog  
  Qt: `decb69391 355dd31f5` — Add filter edit to BannedDlg.
- [x] **Q096** `chosen` [S] Ability to reorder column of "User Accounts" and "Online Users" dialog  
  Qt: `9d2d6b199 37cb37c93` — Classic OnlineUsersDlg/UserAccountsDlg use list controls; enable header drag reorder (LVS_EX_HEADERDRAGDROP).
- [x] **Q095** `chosen` [M] Ability to hide some elements of main window  
  Qt: `?` — Hide main-window elements option; Classic has fixed layout with splitter, add show/hide options in WindowPage.
- [x] **Q094** `chosen` [S] Ability to sort Ban List  
  Qt: `0893aa72b` — Sort in Classic BannedDlg (gui/BannedDlg.cpp); no sorting present.
- [x] **Q093** `chosen` [S] Ability to copy all User Info to clipboard in "User Info" dialog  
  Qt: `4d0cc7513` — Classic has Speak User Info; add copy-all-to-clipboard to UserInfoDlg.
- [x] **Q092** `chosen` [S] Ability to replace existing file on upload  
  Qt: `ddc84764e` — Classic upload has no replace-existing option; add check to upload flow (FilesTab).
- [x] **Q091** `chosen` [S] Ability to customize date and time format  
  Qt: `de99da736` — Classic uses IDS_TIMELOCALE fixed format in ChatRichEditCtrl; add setting for date/time format.
- [x] **Q090** `chosen` [L] Ability to customize some Text-To-Speech and status bar messages  
  Qt: `f79a760ab c7c3c9765 3f46a046f` — Classic TextToSpeechPage only toggles events; customizable TTS/status message text needs a new editor and message engine.
- [x] **Q088** `chosen` [M] Ability to "join last joined channel" for each server  
  Qt: `f1f748cee` — Classic has no join-last-channel per server; store last channel in host settings and rejoin on login.
- [x] **Q087** `chosen` [S] Menu to insert MOTD variables in "Server Properties" dialog  
  Qt: `070186282 d865a6873` — ServerPropertiesDlg has MOTD edit; add menu to insert MOTD variables.
- [x] **Q086** `auto` [S] Playback mode "Default" for sound events now also use TeamTalk selected sound device  
  Qt: `c6c5af8f3 618fa4df2` — Same as Q055: sound events should play on TeamTalk-selected output device (PlaySoundThread).
- [x] **Q085** `chosen` [S] **(partial)** "Check for Update" in "Help" menu  
  Qt: `ab538d1e7` — Classic has URL_APPUPDATE in AppInfo.h for update check but no Check for Update help menu item.
- [x] **Q083** `chosen` [S] Context menu to move banned/unbanned users to banned/unbanned list in "Banned Users" dialog  
  Qt: `0893aa72b` — Classic BannedDlg has no context menu to move bans between lists.
- [x] **Q082** `chosen` [S] Radio buttons for Gender, Sound System and Status mode changed to combo boxes  
  Qt: `88dc45f4f e92b386fe 31a4d9426` — Classic uses radio buttons in ChangeStatusDlg/SoundSysPage; combo boxes are an accessibility tweak.
- [x] **Q081** `chosen` [S] Replaced readonly edit fields by labels in "User Info" and "Server Statistics" dialogs   — kept read-only edit fields: Win32 standard, reachable by Tab and read by screen readers (Qt switched to labels because QLineEdit read-only was noisy)
  Qt: `00ffd9196 073dc5988 45dd68925` — Classic user info/server stats dialogs use edit fields; labels or read-only handling for screen readers.
- [x] **Q078** `chosen` [S] Use Qt checkable flag in user rights list of "User Accounts" dialog to allow screenreader to see if an item is checked   — no change needed: User Accounts rights are standard checkboxes, screen readers announce checked/unchecked
  Qt: `ab96099c5` — Classic UserAccountsDlg rights are checkboxes (IDC_CHECK_*); screen reader already sees checked state, low value.
- [x] **Q076** `chosen` [M] Redesigned "Sound Events" and "Shortcuts" tabs in "Preferences" dialog  
  Qt: `27638ef65 632f95ac0` — Redesign Sound Events and Shortcuts pages in Classic preferences (SoundEventsPage tree); accessibility/usability.
- [x] **Q075** `chosen` [L] "Connect to a Server" and "User Accounts" dialog simplified with multiple sub dialogs  
  Qt: `a001bf312 40c5cb633` — Qt split Connect and User Accounts into sub dialogs; Classic HostManagerDlg/UserAccountsDlg are single large dialogs; a UX redesign.

### 5.18

- [x] **Q068** `auto` [S] Ask to retranslate Text-To-Speech events and status messages on language change  
  Qt: `1b0256835 c3f8ec282` — Classic has lng_classic languages; prompt on language change to reset TTS/status strings, only relevant if Q090 ported.
- [x] **Q067** `chosen` [S] Remove option "Timestamp messages", use custom templates instead  
  Qt: `fdc064f93` — Classic still has IDC_CHECK_MSGTIMESTAMP checkbox (WindowPage); replace with templates once Q066 exists.
- [x] **Q066** `chosen` [L] Ability to custom chat templates  
  Qt: `fdc064f93 b2235d63d e9f3127d8` — New dialog and template engine for chat message formats; Classic only has fixed formats in ChatRichEditCtrl.
- [x] **Q062** `auto` [S] Nickname and Last Joined Channel are now stored in .tt file  
  Qt: `2afbb7a46 6fb77c8bc` — Classic .tt generation (GenerateTTFileDlg/HostManagerDlg) has no nickname or last-channel fields; add to .tt read/write.
- [x] **Q061** `chosen` [S] Improved "Server Properties" and "Channel" dialog accessibility  
  Qt: `720a28b1d 42bd8a964` — Accessibility labels/tab order for ServerPropertiesDlg and ChannelDlg in .rc; improvement of dialog definitions.
- [x] **Q060** `chosen` [L] Ability to change chat history to list view in "Preferences" dialog  
  Qt: `1ef145dd8` — Classic chat history is a CRichEdit (ChatRichEditCtrl); a list-view alternative with accessible items would be a new control.
- [x] **Q059** `chosen` [M] Ability to send toast notifications on Linux and Windows  
  Qt: `bfb80ffd0` — No toast notification support in Classic; add Windows toast for events with a Preferences option.
- [x] **Q058** `chosen` [S] Ability to sort by "Last Login Time" in "User Accounts" dialog  
  Qt: `370d0f4a6` — Add sort by last login time in UserAccountsDlg list; depends on Q057.
- [x] **Q057** `chosen` [S] Last login time shown in "User Accounts" dialog  
  Qt: `ec5037f7c` — UserAccountsDlg has no last login column; UserAccount.tmLastLoginTime from SDK could be displayed.
- [x] **Q055** `chosen` [S] Option to use TeamTalk Sound Output device for default sound event playback mode  
  Qt: `618fa4df2 c6c5af8f3` — Classic PlaySoundThread uses default device; add option to play sound events on the selected TeamTalk output device.
- [x] **Q054** `auto` [S] All byte sizes converted to local format  
  Qt: `707ec4eb3 b6d9a3e66 341103788 c09d6431c` — Classic hardcodes KB/KBytes (ChatRichEditCtrl, FilesTab, FileTransferDlg); use locale-aware size formatting (StrFormatByteSize).
- [x] **Q053** `chosen` [S] Ability to restore all custom Text-To-Speech and status bar events to default values  
  Qt: `30ee43f2e` — Depends on custom TTS/status messages (Q090); add Restore defaults button to TextToSpeechPage.
- [x] **Q052** `chosen` [S] Indication when user is sharing desktop in channel list  
  Qt: `8728387b7` — SessionTreeCtrl.cpp has no desktop-sharing indicator for users; add text/emoji when user has desktop session.
- [x] **Q051** `auto` [M] Support "{username}" variable for majority of TTS and status events related to user action  
  Qt: `130b8e626 de1de6643` — Needs customizable TTS/status message templates with {username}; Classic TextToSpeechPage only has per-event toggles (tree of TTS_* flags).
- [x] **Q050** `chosen` [M] **(partial)** Media tab in main window for controlling media file streaming  
  Qt: `95b1b8eb6` — Classic has CStreamMediaDlg (gui/StreamMediaDlg.cpp) for stream/pause/stop but no media tab in the main window.

### 5.19

- [x] **Q042** `chosen` [S] Option to ask confirmation on exit  
  Qt: `89b71f680` — Classic OnClose/OnFileExit call Exit() with no confirmation; add confirm MessageBox + setting checkbox in a Preferences page
- [x] **Q041** `chosen` [M] Ability to define status message for each server  
  Qt: `370f48e49 a09c9e0f7 86bdae164` — Classic stores a single global StatusMessage (ClientXML Get/SetStatusMessage); add per-host status message in HostEntry/HostManagerDlg and apply on login
- [x] **Q040** `chosen` [S] **(partial)** Status message shown in "Preferences" dialog  
  Qt: `370f48e49` — Classic has status message via Me > Change status (F6, ChangeStatusDlg) but not shown in Preferences General page; add edit field to GeneralPage
- [x] **Q038** `auto` [S] Ctrl+Shift+R to generate tt:// URL for current channel  
  Qt: `5b6a8ed19` — Classic has no tt:// URL generation for current channel (only parses tt:// in OnTeamTalkLink); add menu item/accelerator that builds URL from host + TT_GetChannelPath/password and copies to clipboard
- [x] **Q037** `auto` [S] Ctrl+Alt+Shift+C to copy all chat list history  
  Qt: `de97c925d` — Classic has no copy-all-history command; add context menu item/accelerator in ChatRichEditCtrl to copy full chat text
- [x] **Q036** `auto` [S] Ctrl+Shift+C to copy only message content in chat list  
  Qt: `de97c925d` — Classic chat context menu only has Copy of selection (ChatRichEditCtrl::OnPopupCopy); add copy-message-content-only command (strip timestamp/nick) with Ctrl+Shift+C

### 5.22

- [x] **Q021** `chosen` [M] Easy log on to server using Join Code  
  Qt: `533e25c12` — Classic has no join code support; add join-code field/generation in HostManagerDlg/Connect flow using TT_ library join code API and BearWare login (check library support)
- [x] **Q020** `auto` [S] Speak Client Statistics now refreshes network latency on Ctrl+T  
  Qt: `63d644f57 b9fe0cb58` — Classic has no Speak Client Statistics (Ctrl+T) command at all; add menu item/accelerator in TeamTalk.rc + handler in TeamTalkDlg.cpp using TT_GetClientStatistics (ping/rx/tx) and Prism speech

### 5.23

- [x] **Q010** `chosen` [L] Ability to forward/rewind media stream using keyboard  
  Qt: `791e468dd` — Classic has no media-file playback position/seek control for streamed files (only volume slider, StreamMediaDlg); needs playback control UI with TT_UpdateStreamingMediaFileChannel offset and keyboard seek
- [x] **Q009** `chosen` [L] Ability to customize all shortcuts  
  Qt: `e66b84514` — Classic main shortcuts are a fixed accelerator table (TeamTalk.rc IDR_ACCELERATOR2/3) and ShortcutsPage only covers global hotkeys; need configurable accelerator table with persistence and editor UI
- [x] **Q008** `chosen` [L] Ability to reply to chat messages from the message history  
  Qt: `f71c32b97` — Classic chat is a RichEdit (gui/ChatRichEditCtrl.cpp, ChatTab.cpp) with no per-message selection or reply/quote; needs message-level selection model and context menu action to insert quote into message box
- [x] **Q007** `auto` [M] Channel types can now be specified in .tt files  
  Qt: `dd64e5d56` — Classic .tt load (OnTeamTalkFile / TTFile in settings/ClientXML.cpp) and GenerateTTFileDlg ignore channel types; add chantype read/write in HostEntry plus channel-type options when creating the channel on join
- [x] **Q006** `auto` [S] Play sound event when the sound event is enabled  
  Qt: `04d0a5243` — Classic SoundEventsPage should call PlaySoundEvent/PlaySound preview when a sound event checkbox is toggled on (gui/SoundEventsPage.cpp)
- [x] **Q005** `chosen` [M] First launch now asks all users whether to enable accessibility settings  
  Qt: `?` — Classic has no first-launch accessibility prompt; on first start (no settings file) ask via MessageBox and enable screen-reader related defaults (speech on events, TTS events, etc.) in TeamTalkDlg init/ClientXML
- [x] **Q002** `chosen` [M] Screen reader backend can now be selected in Preferences dialog (e.g. NVDA, JAWS, SAPI, UIA, Orca)   (compiled and linked with ENABLE_PRISM against Prism v0.17.1, 2026-12-09)
  Qt: `b0cef1f61` — Classic always uses prism_registry_create_best with no choice; add backend combo (enumerate Prism backends) to a Preferences page (e.g. TextToSpeechPage/Sound Events) plus a setting in ClientXML and re-create g_prismBackend on OK

## Declined by user

- **Q261** [L] Dark mode enabled on Windows if selected Personalisation Colour is Dark  
  Qt: `53318d8e3` — No dark mode in Classic MFC; would need theming of all dialogs/controls
- **Q195** [S] Use F6 to switch bitween history and new message field in "Text Message" dialog  
  Qt: `175425214` — CMessageDlg accelerator table IDR_ACCELERATOR1 only has VK_RETURN; add VK_F6 handler toggling focus between m_richHistory and m_richMessage.
- **Q157** [S] Removed public servers from server list  
  Qt: `42f1dec56` — Classic still has public-servers checkbox (HostManagerDlg IDC_CHECK_PUBLICSERVERS, GetShowPublicServers); remove if upstream list is discontinued.
- **Q077** [M] **(partial)** Table view instead of tree view in "Online Users", "User Accounts", "Banned Users", "Server List", "File List", "Server Properties" and "Preferences" dialogs  
  Qt: `a9cfcaeeb 744be30cf 076ad5ead 7df95b72f e68329c25 b0ec096ef` — Classic uses list controls for some dialogs but tree controls in Preferences and others; table-style columns are not consistent.

## Not to port (verify once)

- Q155 inclusive writing: Qt only adds gendered translation variants; English strings unchanged, nothing to port.

| ID | Ver | Item | Status | Qt commits | Note |
|---|---|---|---|---|---|
| Q323 | 5.8.1 | Fixed navigation using left key on columns of channels tree | FIX-QT | `20227cad3` | Qt channels tree columns navigation |
| Q322 | 5.8.1 | Fixed CTRL+Alt+R to restore streaming permission when disabled | FIX-QT | `66e791407` | Qt-specific restore logic; Classic menu has its own allow media file toggle |
| Q321 | 5.8.1 | Fixed Home and End keys behavior on tab bars | FIX-QT | `2739053d0` | Qt tab bar key handling |
| Q320 | 5.8.1 | Fixed "View user information" from online users dialog | FIX-QT | `e41adaf31` | Qt online users dialog bug |
| Q319 | 5.8.1 | Fixed a case where enter should pressed twice in file combobox to play a file in stream media dialog | FIX-QT | `9b3bb1f8b bbd155fa8` | Qt QComboBox Enter handling |
| Q318 | 5.8.1 | Fixed Croatian file missing for installed version | NA | `190a7662c` | Qt installer language file |
| Q317 | 5.8.1 | Fixed missing accessible labels in main window | FIX-QT | `46bdecf8a b7265b031` | Qt accessible labels in Qt main window |
| Q316 | 5.8.1 | Fixed Shift+Tab navigation issues in main window | FIX-QT | `1840264c7` | Qt tab order fix |
| Q315 | 5.8.1 | Fixed default values for "Transmit ready in "No interruption" channel" and "Transmit stopped in "No interruption" channel" sound events | NA | `ab79beff8` | Qt default sound values; Classic has its own defaults in ClientXML |
| Q314 | 5.8.1 | Upload time shown on files | HAS | `c55c80e37` | FilesTab.cpp column Date filled from remotefile.szUploadTime |
| Q312 | 5.8.1 | On MacOS, press enter on a channel in channels tree to join or leave the channel | NA | `2739053d0` | macOS-only |
| Q310 | 5.8.1 | Files-tab now has a context menu to download or delete selected file | HAS | `9722b4f23` | FilesTab.cpp OnNMRclickListFiles pops up Channels menu containing download/delete file items |
| Q308 | 5.8.1 | Reply "Yes" when ask for apply default accessibility settings now disable VU-Meter updates | NA | `eeca911c0` | Qt first-run accessibility defaults dialog; Classic has a VU-meter setting (WindowPage m_bVuMeter) already |
| Q307 | 5.8.1 | Ctrl+Shift+G to hear channel status | HAS | `12570acb1` | Ctrl+Shift+G accelerator to ID_CHANNELINFO_SPEAKCHANNELSTATE |
| Q305 | 5.8.1 | Ctrl+G now outputs Text-To-Speech information for selected user/channel | HAS | `60f7b33c4` | Ctrl+G ID_USERINFO_SPEAKUSERINFO / OnUserinfoSpeakuserinfo; channel info via ID_CHANNELINFO_SPEAKCHANNELINFO |
| Q304 | 5.8.1 | Ctrl+Alt+S to quickly enable/disable Text-To-Speech | HAS | `ed96c1692 1f1ffec0b` | Menu Me->Enable Text-To-Speech on Events Ctrl+Alt+S (ID_ME_USESPEECHONEVENTS) |
| Q301 | 5.8.1 | Ability to force SAPI usage for Text-To-Speech events on Windows | NA | `2902ea58c` | Classic TTS uses Prism backend (TeamTalkDlg.cpp g_prismBackend) not Tolk; Qt Tolk SAPI toggle not applicable |
| Q297 | 5.8.2 | Fixed modifier keys not working as hotkeys in 64-bit Windows | FIX-QT | `acaaa4c22` | Qt common.h hotkey modifier definition; Classic uses its own hotkey code |
| Q296 | 5.8.2 | Fixed a bug where sounds with default values were not played due to file path | FIX-QT | `d424ed066` | Qt sound file path default handling |
| Q295 | 5.8.2 | Window size is now saved and restored at startup | HAS | `c0b2772dc` | ClientXML Get/SetWindowPlacement, saved in TeamTalkDlg.cpp:2974-2981 |
| Q292 | 5.8.2 | Menu item to control transmission for everyone in a channel | HAS | `307c28efb d8304915b` | Classic Users->Advanced has Allow All Voice/Video/Desktop/MediaFile/Channel Text items (ID_ADVANCED_ALLOWALL*) |
| Q291 | 5.8.2 | Modify who can transmit in a channel has been moved from Users->Advanced to Users->Transmit Control | NA | `2b9660741` | Menu reorganisation in Qt; Classic already has the allow-transmission items under Users->Advanced |
| Q290 | 5.8.2 | Option in Text-to-Speech-tab to speak selected item in lists on macOS | NA | `b227f45c3` | macOS-only |
| Q289 | 5.8.2 | Option in Display-tab to sort channels ascending or by popularity | HAS | `166d8ad6b` | WindowPage IDC_COMBO_SORTCHANNELS ascending/popularity; SessionTreeCtrl SORT_TREE_POLULATED |
| Q288 | 5.8.2 | Option to close file transfer dialog when a transfer completes is now saved | HAS | `3a69ea855` | ClientXML Set/GetCloseTransferDialog saved via TeamTalkDlg.cpp:5637 and applied at 2340 |
| Q287 | 5.8.2 | Option in Display-tab to open a dialog box when being excluded from channel or server | HAS | `3a69ea855` | TeamTalkDlg.cpp OnKicked shows AfxMessageBox for kick from channel/server (always on, no toggle option) |
| Q284 | 5.8.2 | Option to select users for move operation in Online Users dialog using its context menu | HAS | `c17bc4a0c fddb63a69` | OnlineUsersDlg.cpp ID_POPUP_STOREFORMOVE inserts into m_moveusers |
| Q282 | 5.8.3 | Fixed bug where lowering user-timeout in Server Properties would cause a disconnect | HAS | `34173b3af` | SDK/server-level fix; Classic ChangeLog 5.8.3 lists it, comes via TeamTalk5.dll |
| Q281 | 5.8.3 | Fixed bug when client asked for apply settings even if .tt file doesn't contain settings | HAS | `923afa6fc` | TeamTalkDlg.cpp:4985 only prompts when tt.HasClientSetup() |
| Q280 | 5.8.3 | Fixed nickname change for servers using BearWare account | FIX-QT | `e511fba81` | Qt nickname handling for weblogin accounts; Classic calls TT_DoChangeNickname directly |
| Q279 | 5.8.3 | Fixed "Disconnected from server" TTS event emitted repeatedly when connection to server is lost | FIX-QT | `dd09965c8` | Qt TTS event repetition bug |
| Q278 | 5.8.3 | Fixed Cmd+Q not working in non-English translations on macOS | NA | `e6e28e5ef` | macOS only |
| Q277 | 5.8.3 | Fixed AltGr being treated as Ctrl+Alt on Windows | FIX-QT | `b3050d404` | Qt -platform windows:altgr flag; Classic uses native MFC/SDK hotkeys |
| Q276 | 5.8.3 | Fixed "Cancel" button not working in "New Client Instance" dialog | FIX-QT | `45875d27e` | Qt New Instance dialog; Classic uses its own |
| Q275 | 5.8.3 | Fixed issue where user account's initial channel was not joined if channel was hidden | HAS | `0c74a70b9` | TeamTalkDlg.cpp:1286 uses account.szInitChannel when set |
| Q274 | 5.8.3 | Default values for channel and private messages sent applied when switching sounds pack in preferences | NA | `c68b2440d` | Classic has no sounds packs feature |
| Q273 | 5.8.3 | Using close button or Alt+F4 shortcut to close main window will now close all windows on Linux and Windows | FIX-QT | `60e13d4e6 c9be79d96` | Qt multi-window close behaviour; Classic is single main window |
| Q270 | 5.8.3 | Russian translation updated | NA | `6ec13e684 4e1b438c7` | Qt translation only |
| Q267 | 5.8.3 | Alert when characters limit exceeded for channel and private chat | HAS | `ca4781676 37c853d9e` | IDS_MSGCHARSLIMIT alert in TeamTalkDlg.cpp:3056 (channel) and gui/MessageDlg.cpp:195 (private); added in Classic commit 1429b2b3e |
| Q266 | 5.8.3 | Navigating with arrow keys in channels tree now includes entire item text in Text-To-Speech message on macOS | NA | `70641eea4` | macOS only |
| Q259 | 5.9 | Fixed crash issue when using Cmd+4 on macOS 12.2 | NA | `36045d4ad` | macOS only |
| Q258 | 5.9 | Fixed labels for server abuse options in server properties | FIX-QT | `136524930 1a4e93d31 c3d3c620d` | Qt .ui label fix; Classic AbuseTab/ServerProperties have their own labels |
| Q257 | 5.9 | Fixed issue where all users and channels not were listed after initial login | HAS | `1ebbb9c65` | SDK-level fix (event queue size); Classic ChangeLog 5.9 lists it, comes via TeamTalk5.dll |
| Q254 | 5.9 | Support for Indonesian language | HAS | `968b63592` | lng_classic/Indonesian.lng exists |
| Q251 | 5.9 | Media recording settings are restored at startup | HAS | `c308e7792` | Classic stores media/audio log storage in settings (GetAudioLogStorageMode, ClientXML) and applies it; Record Conversations menu check reflects stored setting |
| Q250 | 5.9 | TTS message when navigating with arrow keys on macOS extends to all list | NA | `17966c898` | macOS-only TTS behaviour |
| Q249 | 5.9 | Use context menu to delete a user account in "User Accounts" dialog | HAS | `238448fd9` | CUserAccountsDlg has delete (TT_DoDeleteUserAccount in gui/UserAccountsDlg.cpp); context menu only UI variation |
| Q248 | 5.9 | Use context menu to delete server in "Connect to a Server" dialog | HAS | `1c888330e` | CHostManagerDlg has Delete button (OnButtonDelete); context menu is only a UI variation |
| Q245 | 5.9 | Keyboard hotkey to show/hide main window | HAS | `0436eccbb` | HOTKEY_MIN_RESTORE registered in TeamTalkDlg.cpp (~line 565/599) |
| Q242 | 5.9 | Ability for WASAPI to use sound output device as sound input device (loopback audio) | HAS | `19bde8ab6` | ChangeLog lists it under Accessible Windows 5.9; SDK-level WASAPI loopback devices appear via gui/SoundSysPage.cpp device enumeration |
| Q237 | 5.10 | Removed option "Closed video dialog should return to video-tab" | NA | `93066a388` | Qt video dialog option; not present in Classic. |
| Q236 | 5.10 | Option to disable voice activation when inactive | HAS | `dc077accc` | GeneralPage.cpp IDC_CHECK_IDLEVOX; TeamTalkDlg.cpp uses GetDisableVadOnIdle (~4754). |
| Q234 | 5.10 | Restore volume to "Media vs. voice" when using "Default" button on user volume dialog | HAS | `b3bc0d930` | UserVolumeDlg.cpp OnBnClickedButtonDefault resets both voice and media file volume to SOUND_VOLUME_DEFAULT. |
| Q233 | 5.10 | Support for Ubuntu 22 | NA | `c3ba9d3ae` | Ubuntu 22 support. |
| Q232 | 5.10 | Add missing labels on trees of Online Users and Server List dialog | NA | `626342ad7 8edea7cb3 eb55a9c82` | Qt accessible tree labels; Classic uses native list views. |
| Q231 | 5.10 | Runs on Windows 7 (again) by using Qt DLLs | NA | `251315cb7` | Qt DLL deployment for Windows 7. |
| Q226 | 5.10 | Choose language at first startup | HAS | `49376488f` | Wizard WizWelcomePage.cpp has "Use another installation language" combo at first startup. |
| Q224 | 5.11 | Fixed username/password not being applied in "Generate .tt File" dialog | FIX-QT | `a4f40a72f` | Qt Generate .tt file override-settings bug. |
| Q223 | 5.11 | Fixed request to create folder for channel and private histories if none is specified in "Store conversation" dialog | FIX-QT | `4968ddda9` | Qt Save conversation dialog prompting bug; Classic MediaStorageDlg uses BrowseForFolder. |
| Q222 | 5.11 | Added keyboard shortcuts to "Online Users" dialog on macOS and Windows (Qt 6.4) | HAS | `e7654a98a` | OnlineUsersDlg.cpp has m_hAccel accelerator handling in PreTranslateMessage. |
| Q219 | 5.11 | Checkboxes in "User Accounts" dialog replaced by tree view | NA | `24b461a83` | Qt accessibility change to tree view; Classic uses native checkboxes in IDD_DIALOG_USERACCOUNTS. |
| Q217 | 5.11 | Text-To-Speech message on classroom changes | HAS | `25ebff6ae 393321ff1 1497ad83d` | TextToSpeechPage.cpp has TTS_CLASSROOM_* events (chan msg/voice/video/desktop/media TX). |
| Q216 | 5.11 | BearWare.dk WebLogin changes file permission on TeamTalk5.ini to 600 | NA | `b6cb1ef21` | Unix file permission chmod 600; not applicable on Windows. |
| Q211 | 5.11 | Reconfiguration of selected voice for Text-To-Speech required | NA | `e2ad0ef8a` | Qt TTS voice reconfiguration; not applicable to Classic. |
| Q210 | 5.11 | Option to choose Text-To-Speech language with "Default" engine | NA | `e2ad0ef8a` | Qt TTS engine language option; Classic has no built-in TTS engine selection (TTS page only selects events). |
| Q208 | 5.11 | "Entry name" in "Connect to a Server" dialog now shows server list name | HAS | `e885e5a50` | HostManagerDlg already has "Entry name" field in server list/host entries (IDS_HOSTMANAGER entry name validation); Qt change is for server-list entries only. |
| Q206 | 5.11 | Option to configure sound events volume | HAS | `8b92dd1e3` | Preferences Sound Events page has slider IDC_SLIDER_CLIENTSOUNDS_VOL "Sound events vs. voice volume" (SoundEventsPage). |
| Q205 | 5.11 | See Qt version on "About" dialog | NA | `a94525e0a 4bc04f042` | Qt version in About; Classic is MFC. |
| Q204 | 5.11 | Windows changed to Qt 6.4 means Windows 10 is minimum | NA | `?` | Qt build requirement. |
| Q203 | 5.11 | MacOS changed to Qt 6.4 means macOS 10.14 is minimum | NA | `?` | macOS Qt minimum version. |
| Q202 | 5.12 | Windows updated to Qt 6.5.0-dev | NA | `?` | Windows Qt update. |
| Q201 | 5.12 | macOS updated to Qt 6.4.1 | NA | `?` | macOS Qt update. |
| Q200 | 5.12 | Fixed systematic disconnect if server list configured to show at startup and starting from TT:// URL or TT file | FIX-QT | `07ddd617c` | Qt server-list-at-startup combined with tt URL bug; Classic has no server list at startup and skips autoconnect if link given (TeamTalkDlg.cpp:2812). |
| Q198 | 5.12 | Fixed missing label for "Media files RX/TX" on "Server statistics" dialog | HAS | `40d87efd3` | ServerStatisticsDlg.cpp has IDC_EDIT_MEDIAFILERXTX field. |
| Q197 | 5.12 | Fixed user text message sent and channel message sent sound not reset when changing sounds pack | FIX-QT | `7cd271644` | Qt sound pack switching bug; Classic has no sound packs. |
| Q194 | 5.12 | Ability to clear text message history | HAS | `e32ee0769` | CChatRichEditCtrl context menu "Clear all" (ID_POPUP_CLEARALL) on m_richHistory in CMessageDlg clears the history view. |
| Q192 | 5.12 | See sort order in "Sort by" context menu on files list, user accounts and server list | NA | `fbad9570a 4bfac6fc5` | Qt context menus "Sort by"; Classic has only a channel sort combo in WindowPage and no sort menus on files/accounts/servers lists. |
| Q189 | 5.12 | Sound events can be configured to play one by one in "Preferences" dialog | HAS | `899e97f27 88506180a` | SoundEventsPage.cpp IDC_COMBO_PLAYBACK_MODE has "One by one" (PLAYBACKMODE_SYNC) / Interrupt previous / All at once. |
| Q186 | 5.13 | OPUS updated to v1.4 | NA | `2bca07b38` | Library dependency update shared via TeamTalkLib. |
| Q185 | 5.13 | Minimum supported macOS is now 11.0 (Big Sur) | NA | `feb9b5142` | macOS requirement. |
| Q184 | 5.13 | Qt updated to 6.5.0 on macOS and Windows 10/11 | NA | `?` | Qt toolkit update. |
| Q183 | 5.13 | Fixed bug when removing operator status in temporary channel | FIX-QT | `?` | Qt temporary channel operator handling. |
| Q182 | 5.13 | Fixed Upload/download button and menu item not display for admin outside channel | FIX-QT | `?` | Classic upload requires being in a channel (OnUpdateChannelsUploadfile) and files tab shows own channel only; Qt-specific browsing fix. |
| Q181 | 5.13 | Fixed keyboard navigation on "File transfer" dialog | FIX-QT | `?` | Qt file transfer dialog keyboard nav. |
| Q180 | 5.13 | Fixed microphone vu meter update not disabled correctly at first startup when enabled default accessibility options | FIX-QT | `b78993110` | Qt accessibility-defaults first-startup bug. |
| Q179 | 5.13 | Import .tt File button moved to "Store Server Information" group box in "Server List Dialog" | NA | `908628127` | Layout change; Classic HostManagerDlg already has IDC_BUTTON_IMPORTTTILE. |
| Q167 | 5.13 | Ban offline users from "Online Users" dialog | HAS | `ca96d7315,591300785` | OnlineUsersDlg.cpp ID_POPUP_KICKANDBAN handles nUserID==0 (logged out user) via TT_DoBan on IP. |
| Q165 | 5.13 | Add missing labels on "Font color" and "Background color" buttons on "Video settings" dialog | FIX-QT | `09d7c3c70` | Qt video settings dialog label fix. |
| Q164 | 5.13 | Accessible description on more dialogs to avoid potential screenreader freeze | FIX-QT | `b11226299` | Qt screenreader accessible descriptions. |
| Q163 | 5.13 | Moved "Refresh Sound Devices" from "Input Devices" submenu to "Sound Configuration" menu | NA | `?` | Qt menu layout; Classic has Refresh devices button on sound page (IDC_BUTTON_REFRESHSND). |
| Q161 | 5.14 | Changed to Qt 6.6 beta2 on macOS and Windows | NA | `?` | Qt toolkit update. |
| Q160 | 5.14 | Vietnamese translation | HAS | `510a78361,c0bc56484` | lng_classic/Vietnamese.lng exists. |
| Q159 | 5.14 | State of "Hear myself" restored at startup | NA | `70d613384` | Classic has no Hear myself feature (only loopback test in SoundSysPage). |
| Q150 | 5.15 | Changed to Qt 6.6.1 on macOS and Windows | NA | `?` | Qt toolkit update. |
| Q149 | 5.15 | Fixed users still showning channel in Online Users dialog | FIX-QT | `19d32781b,4a79e80fd` | Qt Online Users model refresh bug. |
| Q147 | 5.15 | Fixed state of "Close when completed" checkbox on "Transfer file" dialog | HAS | `af17e740b` | TeamTalkDlg.cpp:2340 initialises m_bAutoClose from GetCloseTransferDialog and saves it on close (5637). |
| Q145 | 5.15 | Option in Text-To-Speech-tab to configure whether to try SAPI when screenreader is not available | NA | `8f593422a` | Classic speaks via Prism backend (Helper.cpp AddTextToSpeechMessage), no Tolk/SAPI fallback option. |
| Q143 | 5.15 | Client version shown in "View User Information" dialog | HAS | `a52d426fd` | UserInfoDlg.cpp has IDC_EDIT_CLIENTNAME and IDC_EDIT_CLIENTVER. |
| Q139 | 5.15 | Multi selection in Banned Users dialog | HAS | `ca814c726` | BannedDlg list boxes use LBS_MULTIPLESEL (TeamTalk.rc IDC_LIST_BANNED/UNBANNED). |
| Q135 | 5.15 | Added Persian language | HAS | `32dcc106d,c44158b49` | lng_classic/Persian.lng exists. |
| Q134 | 5.15 | Added Korean language | HAS | `e6f93041c,51f16f25a` | lng_classic/Korean.lng exists. |
| Q131 | 5.15 | PulseAudio support on Ubuntu 22 | NA | `119edbbb1` | Linux PulseAudio. |
| Q130 | 5.15.1 | Changed to Qt 6.7.0beta1 on macOS | NA | `?` | macOS Qt beta update. |
| Q129 | 5.15.1 | Fixed crashes and missing dialogs when using VoiceOver on macOS | NA | `90ee1fdde` | macOS VoiceOver/Qt only. |
| Q128 | 5.16 | Windows and macOS updated to Qt 6.7.0 | NA | `?` | Qt toolkit update. |
| Q127 | 5.16 | OPUS codec updated to v1.5.1 | NA | `11ca2464e` | Library dependency update done in shared TeamTalkLib/toolchain. |
| Q126 | 5.16 | Fixed sort by size on file list | FIX-QT | `10be5ae2e` | Classic FilesListCtrl has no column sorting at all; sorting would be a new feature, not this fix. |
| Q125 | 5.16 | Fixed "Gender" property not being saved in .tt files | FIX-QT | `3e962a5d6` | Qt used !entry.gender; Classic ClientXML.cpp ~2718 uses GENDER_NONE=0 correctly (nGender saved when non-zero). |
| Q124 | 5.16 | Ask for accessibility settings on Linux at first startup | NA | `1319fea9e` | Linux only. |
| Q123 | 5.16 | Don't display server name when disconnected from server where not authentified | FIX-QT | `94e2c449a` | Qt TTS disconnect text fix; Classic has no equivalent server-name TTS on disconnect. |
| Q118 | 5.16.1 | Fixed issue where initial sound event was played over and over again | FIX-QT | `26107e681` | QSoundEffect reuse bug in Qt; Classic uses PlaySoundThread. |
| Q117 | 5.17 | OS version displays in user info | FIX-QT | `99e7f6061` | Qt login OS version via prettyProductName; Classic sends its own client info (not a UI feature). |
| Q116 | 5.17 | Windows and macOS updated to Qt v6.8.0-beta2 | NA | `?` | Qt toolkit update. |
| Q115 | 5.17 | Windows installer translatable | NA | `?` | Qt installer translation; Classic has own installer. |
| Q104 | 5.17 | Support VoiceOver for TTS events using Apple Script | NA | `d04fe3518` | macOS VoiceOver. |
| Q103 | 5.17 | Support Qt Accessibility Announcement for Text-To-Speech events on MacOS and Windows (Qt 6.8) | NA | `88cd5607c 80e30d293` | Qt Accessibility Announcement API; Classic TTS uses its own Tolk/SAPI path. |
| Q102 | 5.17 | Support Idle Time on Linux (X11) | NA | `c312a299d` | Linux X11 only; Classic already uses GetLastInputInfo in TeamTalkApp.cpp. |
| Q089 | 5.17 | Ability to leave current channel from everywhere in main window | HAS | `e9a4cf59d` | TeamTalk.rc has Leave Channel Ctrl+L menu item ID_CHANNELS_LEAVECHANNEL (global accelerator). |
| Q084 | 5.17 | "Move Users" dialog from "Users" -> "Advanced" menu item | HAS | `037d274c6` | TeamTalk.rc ID_ADVANCED_MOVEUSERDIALOG menu item Move User Dialog. |
| Q080 | 5.17 | Fixed labels of edit fields in "Custom Video Format" dialog | FIX-QT | `5ded12ba2` | Qt Custom Video Format dialog label links; Classic uses native dialogs. |
| Q079 | 5.17 | Fixed state of checkable items in "Preferences", "User Account", "Server properties" dialogs not announce by Voice Over on MacOS | NA | `1d6eb9dbb` | macOS VoiceOver specific. |
| Q074 | 5.18 | Fixed untranslated status message on file deletion | FIX-QT | `77fcf5c7d` | Untranslated string in Qt status message. |
| Q073 | 5.18 | Fixed ask to use default sounds pack at every language change (will be asked one last time) | FIX-QT | `4527301b4` | Qt sound pack default prompt on language change. |
| Q072 | 5.18 | Fixed OPUS DTX mode sending too big packets when variable bitrate mode (VBR) was disabled | NA | `?` | OPUS DTX fix in TeamTalkLib, not Qt client code. |
| Q071 | 5.18 | Fixed language not set at first start | FIX-QT | `17201afe9 09e105e18 309cd3fc6` | Qt first-start language prompt logic. |
| Q070 | 5.18 | Fixed sound events disabled when migrating to 5.17 release | FIX-QT | `7e3c14b30` | Qt settings migration bug. |
| Q069 | 5.18 | Fixed gender changed from female to male when migrating to 5.17 release | FIX-QT | `ddc4345c6` | Qt settings migration bug (5.17 migration). |
| Q065 | 5.18 | OPUS updated to v1.5.2 | NA | `?` | Library update in TeamTalkLib/build, not client feature. |
| Q064 | 5.18 | Qt updated to 6.9.0 on macOS and Windows | NA | `?` | Qt toolkit update. |
| Q063 | 5.18 | WebRTC updated from r4332 to r6818 | NA | `?` | Third-party library update in TeamTalkLib, not the Qt client. |
| Q056 | 5.18 | Option to choose bitween text or emoji for user and channel info in channel list | HAS | `d9128d9f1` | WindowPage IDC_CHECK_EMOJI and CSessionTreeCtrl::ShowEmojis give emoji vs text choice. |
| Q049 | 5.19 | Windows and macOS updated to Qt 6.10.0 beta2 | NA | `2b88b322d` | Qt toolkit update |
| Q048 | 5.19 | Fixed file transfer speed display | HAS | `fbd575d88` | Classic FileTransferDlg.cpp already shows KB/sec and bytes/sec (IDS_FILETRANSFERSPEED) |
| Q047 | 5.19 | Fixed crash issue in "Connect to a Server" dialog on macOS 15.1 | NA | `?` | macOS 15.1 crash |
| Q046 | 5.19 | Fixed URL generation cancellation | FIX-QT | `eaaefb603` | Fix of Qt URL generation dialog cancellation; Classic lacks URL generation (see Q038) |
| Q045 | 5.19 | Fixed chat history name not retranslated on language change | NA | `c7bd139ce` | Qt chat history name retranslation |
| Q044 | 5.19 | Fixed idle status message not being restored after network reconnection | FIX-QT | `02f28439c` | Qt idle-status handling; Classic keeps m_nStatusMode/m_szAwayMessage as members across reconnect (TeamTalkDlg.cpp) |
| Q043 | 5.19 | Fixed "Speak Client Statistics", "Enable/Disable Text-To-Speech Events", "Speak User/Channel Info" and "Speak Channel Statistics" availability if TTS events are only sent using push notification | FIX-QT | `5bc160ea3` | Qt TTS-vs-push-notification availability; Classic has no push notification TTS mode |
| Q039 | 5.19 | Bitrate for OPUS is limited to 6-510 in Channel dialog | HAS | `ddfe05088` | Classic ChannelDlg uses OPUS_MIN_BITRATE(6000)/OPUS_MAX_BITRATE(510000) in gui/ChannelDlg.cpp GetBitrateLimits |
| Q035 | 5.20 | Minimum supported macOS version is now 12 (Monterey) | NA | `047068941 08621b598` | macOS requirement |
| Q034 | 5.20 | macOS changed to Qt 6.9.2 (still issues with VoiceOver) | NA | `916b1efc2` | macOS Qt |
| Q033 | 5.20 | Windows updated to Qt 6.10.0 beta4 | NA | `2b88b322d` | Qt toolkit update |
| Q032 | 5.20 | Fixed answering "No" to quit application causing server disconnect | FIX-QT | `2a79fecee 83adf3d35 440340dd7` | Qt quit-confirmation cancel bug; Classic has no exit confirmation at all (see Q042) |
| Q031 | 5.20 | Fixed global status message set to: "general_/statusmsg" | FIX-QT | `ef55ba35d` | Qt settings key bug for status message default |
| Q030 | 5.20 | Fixed check state of server log events on macOS not being visible | NA | `bf4cd9713` | macOS only |
| Q029 | 5.20 | Reintroduce option to speak tree item using TTS on macOS due to Qt issues | NA | `97de4e98a` | macOS only |
| Q028 | 5.20 | TeamTalk5.ini no longer stores values that have the same value as default | NA | `20788771b` | Qt ini-file storage; Classic stores settings as XML (ClientXML) |
| Q027 | 5.21 | Windows changed to Qt 6.9.2 | NA | `916b1efc2` | Qt toolkit update |
| Q026 | 5.21 | Fixed Windows freeze issue closing Preferences dialog | FIX-QT | `?` | Qt Preferences dialog freeze on Windows |
| Q025 | 5.22 | Updated Qt to 6.11 on Windows and macOS | NA | `4297be91c` | Qt toolkit update |
| Q024 | 5.22 | Fixed bug where all servers with same name was deleted on server deletion | FIX-QT | `b761ec11c` | Qt common.cpp host removal; Classic ClientXML::RemoveHostManagerEntry deletes only first match and breaks |
| Q023 | 5.22 | Fixed bug where only first resolved IP-address was used for connection attempt | HAS | `2ee8b891b` | Library fix in TeamTalk5.dll connect logic; Classic benefits automatically via TT_Connect |
| Q022 | 5.22 | Fixed bug where the value of the Show chat history as list view instead of text edit setting was sometimes deleted | FIX-QT | `14e7855ae` | Qt-only setting (chat history as list view) |
| Q019 | 5.22 | Ukrainian translation | NA | `c87000adb` | Qt .ts translation (Classic uses lng_classic files; Ukrainian could be added separately) |
| Q018 | 5.22 | Option to disable sound device detection notifications in statusbar events | NA | `3f08aa2e4` | Classic has no sound device hot-plug detection notifications in the status bar (no CLIENTEVENT_SOUND device handling) |
| Q017 | 5.22 | Ability to stream AAC, Vorbis, etc. on Windows | HAS | `1b42faff9` | Library-level (FFmpeg on Windows in TeamTalk5.dll); Classic stream-media file dialog accepts all files (gui/StreamMediaDlg.cpp OnBnClickedButtonBrowse *.*), so formats work once DLL built with FFmpeg |
| Q016 | 5.23 | Ubuntu 22 is no longer supported | NA | `22cde60e3` | Ubuntu platform support |
| Q015 | 5.23 | Updated Qt to 6.12.0 on Windows and macOS | NA | `4297be91c d1c984a45` | Qt toolkit update |
| Q014 | 5.23 | Fixed shortcut keys display order on Linux | NA | `?` | Linux-only shortcut display order |
| Q013 | 5.23 | Fixed classroom transmission permissions being cleared when changed from another channel | FIX-QT | `2252259b3` | Bug in Qt channelstree.cpp transmit-user icon/cache handling; Classic reads channel via TT_GetChannel on demand |
| Q012 | 5.23 | Fixed crash issue when invoking context menu in Server List dialog | FIX-QT | `?` | Qt Server List dialog context menu crash; Classic uses HostManagerDlg |
| Q011 | 5.23 | Fixed compilation time display on Linux (Qt5) | NA | `b573d5b30` | Linux Qt5 compile-time display |
| Q004 | 5.23 | Simplified changing profile with Profiles dialog | NA | `7fe4d0e88` | Qt Profiles dialog redesign; Classic has its own profile select/new/delete prompt (TeamTalkDlg.cpp ~7224) |
| Q003 | 5.23 | Added screen reader support on Linux via Speech Dispatcher and Orca | NA | `b0cef1f61` | Linux-only (Speech Dispatcher/Orca); Classic is Windows MFC |
| Q001 | 5.23 | Replaced Tolk with Prism for screen reader support | HAS | `b0cef1f61` | Classic switched to Prism in same commit: Helper.cpp (prism_backend_output), TeamTalkDlg.cpp (prism_init/registry_create_best), CMakeLists BUILD_TEAMTALK_CLIENT_PRISM |
