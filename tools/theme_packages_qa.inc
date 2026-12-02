static void qa_theme_packages(void)
{
    const char *root="RAM:AmiRocket-ExtensionQA";BPTR lock;ArThemeFile file,read;char error[192],path[512]={0},id[32]={0},meta[560];ULONG original;int before;
    Prefs *prefs=ar_malloc(sizeof(Prefs));PluginCatalog *catalog=ar_malloc(sizeof(PluginCatalog));
    qa_trace("QA theme editor, import/export, catalogue and plugin packages\n");
    lock=CreateDir(root);if(lock)UnLock(lock);theme_catalog_load("AmiRocket:");QA(theme_count()>=14);QA(theme_find("classic")>0&&theme_find("contrast")>0);
    original=theme_get(theme_find("classic"))->rgb[TC_TEXT];theme_editor.obj=theme_editor_build(theme_find("classic"));theme_editor.win=theme_editor.obj?RA_OpenWindow(theme_editor.obj):NULL;QA(theme_editor.win!=NULL);
    if(theme_editor.win){theme_editor_rows();theme_editor_select(TC_TEXT);SetGadgetAttrs((struct Gadget *)theme_editor.color,theme_editor.win,NULL,STRINGA_TextVal,(ULONG)"123456",TAG_END);QA(theme_editor_color()&&theme_editor.draft.rgb[TC_TEXT]==0x123456);QA(theme_get(theme_find("classic"))->rgb[TC_TEXT]==original);theme_editor_preview_draw();QA(theme_editor.preview_ready);
        SetGadgetAttrs((struct Gadget *)theme_editor.color,theme_editor.win,NULL,STRINGA_TextVal,(ULONG)"ZZZZZZ",TAG_END);QA(!theme_editor_color()&&theme_editor.draft.rgb[TC_TEXT]==0x123456);
        theme_editor_preview_release();SetAttrs(theme_editor.list,LISTBROWSER_Labels,~0UL,TAG_END);free_list(&theme_editor.nodes);theme_editor.win=NULL;DisposeObject(theme_editor.obj);theme_editor.obj=NULL;}
    theme_to_file(theme_find("classic"),&file);ar_strlcpy(file.id,"qa_custom_theme",sizeof(file.id));ar_strlcpy(file.name,"QA Custom Theme",sizeof(file.name));file.rgb[TC_TEXT]=0x123456;
    QA(theme_save_file("RAM:AmiRocket-ExtensionQA/export.artheme",&file,error,sizeof(error))==0);
    QA(theme_read_file("RAM:AmiRocket-ExtensionQA/export.artheme",&read,error,sizeof(error))==0&&!strcmp(read.id,file.id)&&read.rgb[TC_TEXT]==0x123456);
    QA(theme_install_file(&file,root,error,sizeof(error))==0);theme_catalog_load(root);QA(theme_find("qa_custom_theme")>0&&theme_get(theme_find("qa_custom_theme"))->rgb[TC_TEXT]==0x123456);
    ar_strlcpy(file.id,"classic",sizeof(file.id));QA(theme_install_file(&file,root,error,sizeof(error))<0);
    before=plugins_count();QA(plugin_package_install("AmiRocket:Plugins/checklist.arp",root,id,path));QA(!strcmp(id,"checklist")&&plugins_count()==before);
    if(prefs&&catalog){prefs_defaults(prefs);prefs_set(prefs,"workspace.data_dir",root);catalog_scan(catalog,prefs);QA(catalog->count==1&&!strcmp(catalog->entry[0].id,"checklist"));free_list(&catalog->nodes);
        plugins_start_host();prefs_set(prefs,"plugin.checklist.path",path);prefs_set(prefs,"plugin.checklist.enabled","1");plugins_sync(prefs);QA(plugins_count()==1);composer_set("",0);plugins_action(0);composer_capture();QA(strstr(G.hook_buf,"- [ ] First task")!=NULL);
        prefs_set(prefs,"plugin.checklist.enabled","0");prefs_set(prefs,"plugin.meetingnotes.path","AmiRocket:Plugins/meetingnotes.arp");prefs_set(prefs,"plugin.meetingnotes.enabled","1");plugins_sync(prefs);QA(plugins_count()==1);composer_set("",0);plugins_action(0);composer_capture();QA(strstr(G.hook_buf,"Meeting notes - ")&&strstr(G.hook_buf,"Decisions:"));plugins_sync(&G.prefs);
    }
    snprintf(meta,sizeof(meta),"%s.meta",path);DeleteFile(meta);DeleteFile(path);{char *part=(char *)FilePart(path);if(part&&part>path){part[-1]=0;DeleteFile(path);}}
    DeleteFile("RAM:AmiRocket-ExtensionQA/Plugins");DeleteFile("RAM:AmiRocket-ExtensionQA/Themes/qa_custom_theme.artheme");DeleteFile("RAM:AmiRocket-ExtensionQA/Themes");DeleteFile("RAM:AmiRocket-ExtensionQA/export.artheme");DeleteFile(root);theme_catalog_load("AmiRocket:");
    if(prefs)ar_free(prefs);
    if(catalog)ar_free(catalog);
}
