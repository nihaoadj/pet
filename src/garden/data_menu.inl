    // Resolve the shared profile even when opened from Role2..Role8.
    void dataMenu(UINT id){
        if(id==ReleaseNotes){
            MessageBoxW(hwnd,L"园丁像素版  v" GARDEN_LABEL L"\n\n"
                L"自动检查并下载签名更新，下次启动时安装。\n"
                L"园丁会在空闲时挥手提醒，新版首次见面还有小惊喜。\n\n"
                L"在「设置 → 检查更新」里可以改为仅提醒、手动检查，或关闭园丁的主动提醒。",
                L"本次更新",MB_OK);
            return;
        }
        auto dir=port->profile;
        if(dir.empty())return;
        if(id==OpenFolder){
            if(INT_PTR(ShellExecuteW(hwnd,L"open",dir.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
                MessageBoxW(hwnd,L"无法打开数据目录。",title,MB_ICONWARNING);
            return;
        }
        const bool exporting=id==ExportSave,history=id==RecoverSave;
        if(history)dir+=L"\\backups";
        wchar_t file[4096]{};
        if(exporting){
            SYSTEMTIME t{};GetLocalTime(&t);
            swprintf_s(file,L"园丁陪伴-%04u%02u%02u-%02u%02u%02u.dat",
                       t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);
        }
        OPENFILENAMEW pick{sizeof(pick)};
        pick.hwndOwner=hwnd;pick.lpstrFile=file;pick.nMaxFile=DWORD(std::size(file));
        pick.lpstrFilter=L"园丁陪伴存档 (*.dat)\0*.dat\0";pick.lpstrDefExt=L"dat";
        pick.lpstrTitle=exporting?L"导出共享存档（请使用新文件名）":
            history?L"选择备份 · daily 每日 / upgrade 升级前 / before 导入前":L"选择要导入的陪伴存档";
        if(history){
            pick.lpstrInitialDir=dir.c_str();
            if(dir.size()+2<std::size(file))wcscpy_s(file,(dir+L"\\").c_str());
        }
        pick.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY|OFN_DONTADDTORECENT;
        if(!exporting)pick.Flags|=OFN_FILEMUSTEXIST;
        if(!(exporting?GetSaveFileNameW(&pick):GetOpenFileNameW(&pick))){
            if(CommDlgExtendedError())MessageBoxW(hwnd,L"无法打开文件选择窗口。",title,MB_ICONWARNING);
            return;
        }
        if(!ready)return;
        if(!exporting){
            auto prompt=std::wstring(L"将替换所有园丁的共享进度，包括日记、好感、饱腹和专注时长。"
                L"\n导入前会自动备份，窗口和装扮保持不变。\n\n")+file+L"\n\n确定继续吗？";
            if(MessageBoxW(hwnd,prompt.c_str(),history?L"恢复备份":L"导入存档",
                           MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES || !ready)return;
        }
        companion::Event event{exporting?Request::ExportData:Request::ImportData};
        event.path=std::make_shared<const std::wstring>(file);
        if(!port->send(std::move(event)))MessageBoxW(hwnd,L"请求未发送，请重新尝试。",title,MB_ICONWARNING);
    }
    void transferResult(companion::Transfer result){
        using companion::Transfer;
        const wchar_t* message=L"无法写入存档或备份，请检查磁盘空间和目录权限。";
        switch(result){
        case Transfer::Imported:readMark=0;speech.say(hwnd,L"大家的陪伴存档都更新啦。");return;
        case Transfer::Exported:speech.say(hwnd,L"陪伴存档已导出。");return;
        case Transfer::Exists:message=L"文件已存在，请换一个新文件名。";break;
        case Transfer::Destination:message=L"请选择自动备份目录以外的位置，并使用 .dat 扩展名。";break;
        case Transfer::Busy:message=L"请先结束专注或休息，等大家进食和互动完成后再导入。";break;
        case Transfer::Newer:message=L"存档来自更新的版本，请升级园丁后再导入。";break;
        case Transfer::Invalid:message=L"无法读取文件，或存档校验未通过。当前进度未更改。";break;
        default:break;
        }
        MessageBoxW(hwnd,message,L"数据管理",MB_ICONWARNING);
    }
