"""api_map.py - como o TCBManajer.java conversa com o resto do port.

Tudo o que nao estiver aqui (ou no proprio TCBManajer) faz o tradutor FALHAR com a linha do Java.

METHODS[(classe_java, metodo, aridade)] = (template_C, tipo_java_de_retorno)
  {obj} = expressao C do objeto (ponteiro); {0}, {1}... = argumentos ja traduzidos.
  Argumentos GL10/Context do Android simplesmente nao aparecem no template.
STATIC[(classe_java, metodo, aridade)] = (template_C, tipo_java_de_retorno)
EXT_FIELDS[(classe_java, campo)] = (expressao_C com {obj}, tipo_java)  -- campos de objetos externos
                                    cujo nome/forma muda em C (o resto vem dos .java parseados)
FIXED_ARRAYS[(classe_java, campo)] = tamanho  -- arrays que no C sao vetores fixos dentro da struct
NEW[classe_java] = (template_C com {0}.., tipo_java)
CTYPES[tipo_java] = tipo C (ponteiro para objetos)
"""

CTYPES = {
    'int': 'int32_t', 'short': 'int16_t', 'byte': 'int8_t', 'char': 'uint16_t', 'long': 'int64_t',
    'float': 'float', 'double': 'double', 'boolean': 'bool', 'void': 'void',
    'String': 'const char *',
    'TCB': 'TCB *', 'ObjReq': 'ObjReq *', 'GlobalWork': 'GlobalWork *', 'GameData': 'GameData *',
    'SpriteData': 'SpriteData *', 'GameData.SpriteData': 'SpriteData *',
    'StringTexture': 'StringTexture *', 'Controller': 'Controller *', 'KeyData': 'KeyData *',
    'AndroidGLTexture': 'AndroidGLTexture *', 'offscreen': 'offscreen *', 'NewsData': 'NewsData *',
    'RectF': 'RectF *', 'TCBManajer': 'TCBManajer *', 'AutoCardTask': 'AutoCardTask *',
    'smapInit': 'smapInit *', 'Downloader': 'Downloader *', 'BluetoothManajer': 'BluetoothManajer *',
    'StringBuilder': 'JStrBuf *',
    # Android sem uso real no PSP: so ocupam o lugar
    'GL10': 'void *', 'AndroidGLView_gw': 'GlobalWork *', 'Context': 'void *', 'Graphics2D': 'void *', 'AndroidGLView': 'void *',
    'MediaPlayer': 'void *', 'SoundPool': 'void *', 'HashMap': 'void *', 'AlertDialog': 'void *',
}

# Campos de objetos externos com forma diferente no C.
EXT_FIELDS = {
    ('GlobalWork', 'gl'): ('NULL', 'GL10'),
    ('GlobalWork', 'context'): ('NULL', 'Context'),
    ('GlobalWork', 'glview'): ('({obj})', 'AndroidGLView_gw'),     # glview.X(...) -> GLView_X(gw)
    ('GlobalWork', 'keyData'): ('(&({obj})->keyData)', 'KeyData'),
    ('GlobalWork', '_smapInit'): ('(&({obj})->_smapInit)', 'smapInit'),
    ('GlobalWork', 'download'): ('Downloader_getInstance()', 'Downloader'),
    ('GameData', 'NAME'): ('(({obj})->NAME)', 'String'),
    ('RectF', 'left'): ('(({obj})->left)', 'float'),
    ('RectF', 'top'): ('(({obj})->top)', 'float'),
    ('RectF', 'right'): ('(({obj})->right)', 'float'),
    ('RectF', 'bottom'): ('(({obj})->bottom)', 'float'),
    ('Graphics2D', 'iFlashCount'): ('(*G2D_flashCountRef())', 'int'),
    ('GlobalWork', 'build_model'): ('"PSP"', 'String'),     # Build.MODEL
}

# Campos estaticos de classes externas: GlobalH.isPriv etc.
EXT_STATIC_FIELDS = {
    ('GlobalH', 'isPriv'): ('false', 'boolean'),
    ('GlobalH', 'dataFolder'): ('GlobalH_dataFolder()', 'String[]'),
}

FIXED_ARRAYS = {
    ('TCB', '_work'): 24,
    ('ObjReq', 'LinkData'): 13, ('ObjReq', 'OptData'): 4, ('ObjReq', 'Work'): 7, ('ObjReq', 'hit'): 50,
    ('ObjReq', 'iSpriteStatus'): 24, ('ObjReq', 'lnk'): 13,
    ('GlobalWork', 'build_version'): 6,
    ('KeyData', 'X'): 10, ('KeyData', 'Y'): 10, ('KeyData', 'ID'): 10, ('KeyData', 'BeginTouch'): 10,
}

METHODS = {
    # Graphics2D (singleton; o 1o argumento GL10 some)
    ('Graphics2D', 'drawMode', 2): ('G2D_drawMode({1})', 'void'),
    ('Graphics2D', 'setColor', 5): ('G2D_setColor({1}, {2}, {3}, {4})', 'void'),
    ('Graphics2D', 'setColorGl', 5): ('G2D_setColorGl({1}, {2}, {3}, {4})', 'void'),
    ('Graphics2D', 'drawTexture', 10): ('G2D_drawTextureRect({1}, {2}, {3}, {4}, {5}, {6}, {7}, {8}, {9})', 'void'),
    ('Graphics2D', 'drawTexture', 16): ('G2D_drawTextureEx({1}, {2}, {3}, {4}, {5}, {6}, {7}, {8}, {9}, {10}, {11}, {12}, {13}, {14}, {15})', 'void'),
    ('Graphics2D', 'drawTexture', 4): ('G2D_drawTextureQuad({1}, {2}, {3})', 'void'),
    ('Graphics2D', 'drawFillRect', 5): ('G2D_drawFillRect({1}, {2}, {3}, {4})', 'void'),
    ('Graphics2D', 'drawRect', 5): ('G2D_drawRect({1}, {2}, {3}, {4})', 'void'),
    ('Graphics2D', 'clear', 1): ('G2D_clear()', 'void'),
    ('Graphics2D', 'clearMatrix', 1): ('G2D_clearMatrix()', 'void'),
    ('Graphics2D', 'flash', 1): ('G2D_flash()', 'void'),
    ('Graphics2D', 'setMatrix', 7): ('G2D_setMatrix({1}, {2}, {3}, {4}, {5}, {6})', 'void'),
    ('Graphics2D', 'scal', 4): ('G2D_scal({1}, {2}, {3})', 'void'),
    ('Graphics2D', 'translate', 4): ('G2D_translate({1}, {2}, {3})', 'void'),
    ('Graphics2D', 'bindTexture', 2): ('G2D_bindTexture({1})', 'void'),
    ('Graphics2D', 'viewport', 5): ('G2D_viewport({1}, {2}, {3}, {4})', 'void'),
    ('Graphics2D', 'dispose', 0): ('G2D_dispose()', 'void'),
    ('Graphics2D', 'Init', 0): ('G2D_Init()', 'void'),

    # SoundEffect (singleton; Context some)
    ('SoundEffect', 'dispose', 0): ('SoundEffect_dispose()', 'void'),
    ('SoundEffect', 'load', 2): ('SoundEffect_load({1})', 'int'),
    ('SoundEffect', 'playSE', 2): ('SoundEffect_playSE({0}, {1})', 'void'),
    ('SoundEffect', 'stopSE', 0): ('SoundEffect_stopSE()', 'void'),
    ('SoundEffect', 'loadAudioTrack', 2): ('SoundEffect_loadAudioTrack({1})', 'int'),
    ('SoundEffect', 'releaseAudio', 0): ('SoundEffect_releaseAudio()', 'void'),
    ('SoundEffect', 'playAudio', 2): ('SoundEffect_playAudio({0}, {1})', 'void'),
    ('SoundEffect', 'stopAudio', 0): ('SoundEffect_stopAudio()', 'void'),
    ('SoundEffect', 'playBgm', 4): ('SoundEffect_playBgm({1}, {2}, {3})', 'void'),
    ('SoundEffect', 'stopBgm', 0): ('SoundEffect_stopBgm()', 'void'),

    # GameData / SpriteData
    ('GameData', 'Init', 4): ('GameData_InitFile({obj}, {0}, {1}, {2}, {3})', 'boolean'),
    ('GameData', 'Dispose', 1): ('GameData_Dispose({obj}, {0})', 'void'),
    ('GameData', 'getImage', 1): ('GameData_getImage({obj}, {0})', 'int'),
    ('GameData', 'getImageWidth', 1): ('GameData_getImageWidth({obj}, {0})', 'int'),
    ('GameData', 'getImageHeight', 1): ('GameData_getImageHeight({obj}, {0})', 'int'),
    ('GameData', 'getData', 1): ('GameData_getData({obj}, {0})', 'byte[]'),
    ('GameData', 'getSprite', 0): ('GameData_getSprite({obj})', 'SpriteData'),
    ('GameData', 'getSoundCount', 0): ('GameData_getSoundCount({obj})', 'int'),
    ('GameData', 'getSoundData', 1): ('GameData_getSoundData({obj}, {0})', 'byte[]'),
    ('SpriteData', 'getData', 0): ('SpriteData_getData({obj})', 'byte[]'),
    ('SpriteData', 'getImage', 1): ('SpriteData_getImage({obj}, {0})', 'int'),
    ('SpriteData', 'getImageWidth', 1): ('SpriteData_getImageWidth({obj}, {0})', 'int'),
    ('SpriteData', 'getImageHeight', 1): ('SpriteData_getImageHeight({obj}, {0})', 'int'),

    # StringTexture / AndroidGLTexture / offscreen
    ('StringTexture', 'drawString', 6): ('JRectF_tmp(StringTexture_drawString({obj}, {0}, {1}, {2}, {3}, {4}, {5}, &JRectF_last))', 'RectF'),
    ('StringTexture', 'CreateBitmap', 2): ('StringTexture_CreateBitmap({obj}, {0}, {1})', 'boolean'),
    ('StringTexture', 'clear', 0): ('StringTexture_clear({obj})', 'void'),
    ('StringTexture', 'flash', 1): ('StringTexture_flash({obj})', 'void'),
    ('StringTexture', 'GetImage', 0): ('StringTexture_GetImage({obj})', 'int'),
    ('StringTexture', 'GetWidth', 0): ('StringTexture_GetWidth({obj})', 'int'),
    ('StringTexture', 'GetHeight', 0): ('StringTexture_GetHeight({obj})', 'int'),
    ('StringTexture', 'Dispose', 1): ('StringTexture_Dispose({obj})', 'void'),
    ('AndroidGLTexture', 'GetImage', 0): ('AndroidGLTexture_GetImage({obj})', 'int'),
    ('AndroidGLTexture', 'GetWidth', 0): ('AndroidGLTexture_GetWidth({obj})', 'int'),
    ('AndroidGLTexture', 'GetHeight', 0): ('AndroidGLTexture_GetHeight({obj})', 'int'),
    ('AndroidGLTexture', 'Dispose', 1): ('AndroidGLTexture_Dispose({obj})', 'void'),
    ('AndroidGLTexture', 'loadTexture', 5): ('AndroidGLTexture_loadTextureRange({obj}, {1}, {2}, {3}, {4})', 'boolean'),
    ('AndroidGLTexture', 'loadTexture', 2): ('AndroidGLTexture_loadTexture({obj}, {1})', 'boolean'),
    ('offscreen', 'Init', 3): ('offscreen_Init({obj}, {1}, {2})', 'boolean'),
    ('offscreen', 'bind', 1): ('offscreen_bind({obj})', 'void'),
    ('offscreen', 'bindClear', 1): ('offscreen_bindClear({obj})', 'void'),
    ('offscreen', 'draw', 5): ('offscreen_draw({obj}, {1}, {2}, {3}, {4})', 'void'),
    ('offscreen', 'Dispose', 1): ('offscreen_Dispose({obj})', 'void'),

    # GL10 direto: so aparece no ramo do offscreen (osb), que no PSP nunca existe (Init -> false)
    ('GL10', 'glMatrixMode', 1): ('((void)0)', 'void'),
    ('GL10', 'glViewport', 4): ('((void)0)', 'void'),
    ('GL10', 'glLoadIdentity', 0): ('((void)0)', 'void'),
    ('GL10', 'glOrthof', 6): ('((void)0)', 'void'),

    # RectF (valor devolvido pelo drawString)
    ('RectF', 'width', 0): ('JRectF_width({obj})', 'float'),
    ('RectF', 'height', 0): ('JRectF_height({obj})', 'float'),

    # Controller / KeyData
    ('Controller', 'AddPad', 6): ('Controller_AddPad({obj}, {0}, {1}, {2}, {3}, {4}, {5})', 'int'),
    ('Controller', 'ClearKey', 0): ('Controller_ClearKey({obj})', 'void'),
    ('Controller', 'GetCenterX', 1): ('Controller_GetCenterX({obj}, {0})', 'int'),
    ('Controller', 'GetCenterY', 1): ('Controller_GetCenterY({obj}, {0})', 'int'),
    ('Controller', 'GetCount', 0): ('Controller_GetCount({obj})', 'int'),
    ('Controller', 'GetKeepFrame', 1): ('Controller_GetKeepFrame({obj}, {0})', 'int'),
    ('Controller', 'GetKey', 2): ('Controller_GetKey({obj}, {0}, {1})', 'int'),
    ('Controller', 'GetRange', 2): ('Controller_GetRange({obj}, {0}, {1})', 'int'),
    ('Controller', 'GetSpeed', 1): ('Controller_GetSpeed({obj}, {0})', 'int'),
    ('Controller', 'GetStatus', 2): ('Controller_GetStatus({obj}, {0}, {1})', 'int'),
    ('Controller', 'GetStickAngles', 1): ('Controller_GetStickAngles({obj}, {0})', 'int'),
    ('Controller', 'GetStickRange', 1): ('Controller_GetStickRange({obj}, {0})', 'float'),
    ('Controller', 'GetTapPullX', 0): ('Controller_GetTapPullX({obj})', 'int'),
    ('Controller', 'GetTapPullY', 0): ('Controller_GetTapPullY({obj})', 'int'),
    ('Controller', 'GetTapType', 0): ('Controller_GetTapType({obj})', 'int'),
    ('Controller', 'GetTapX', 0): ('Controller_GetTapX({obj})', 'int'),
    ('Controller', 'GetTapY', 0): ('Controller_GetTapY({obj})', 'int'),
    ('Controller', 'GetX', 1): ('Controller_GetX({obj}, {0})', 'int'),
    ('Controller', 'GetY', 1): ('Controller_GetY({obj}, {0})', 'int'),
    ('Controller', 'Init', 0): ('Controller_Init({obj})', 'void'),
    ('Controller', 'KeyLock', 2): ('Controller_KeyLock({obj}, {0}, {1})', 'void'),
    ('Controller', 'SetKey', 1): ('Controller_SetKey({obj}, {0})', 'void'),
    ('Controller', 'SetKeyCode', 3): ('Controller_SetKeyCode({obj}, {0}, {1}, {2})', 'void'),
    ('Controller', 'SetPad', 5): ('Controller_SetPad({obj}, {0}, {1}, {2}, {3}, {4})', 'void'),
    ('Controller', 'SetPad_Pos', 3): ('Controller_SetPad_Pos({obj}, {0}, {1}, {2})', 'void'),
    ('Controller', 'SetSkipKey', 2): ('Controller_SetSkipKey({obj}, {0}, {1})', 'void'),
    ('KeyData', 'getX', 1): ('KeyData_getX({obj}, {0})', 'int'),
    ('KeyData', 'getY', 1): ('KeyData_getY({obj}, {0})', 'int'),
    ('KeyData', 'isBeginTouch', 1): ('KeyData_isBeginTouch({obj}, {0})', 'boolean'),
    ('KeyData', 'ClearBegin', 0): ('KeyData_ClearBegin({obj})', 'void'),
    ('KeyData', 'Init', 0): ('KeyData_Init({obj})', 'void'),

    # gw.glview.* (AndroidGLView)
    ('AndroidGLView_gw', 'SmapStart', 0): ('GLView_SmapStart({obj})', 'void'),
    ('AndroidGLView_gw', 'SmapEnd', 0): ('GLView_SmapEnd({obj})', 'void'),
    ('AndroidGLView_gw', 'BluetoothStart', 0): ('GLView_BluetoothStart({obj})', 'void'),
    ('AndroidGLView_gw', 'BluetoothEnd', 0): ('GLView_BluetoothEnd({obj})', 'void'),
    ('AndroidGLView_gw', 'startBrowser', 1): ('GLView_startBrowser({obj}, {0})', 'void'),

    # smapInit / Downloader / BluetoothManajer / NewsData
    ('smapInit', 'isEnd', 0): ('smapInit_isEnd({obj})', 'boolean'),
    ('smapInit', 'getError', 0): ('smapInit_getError({obj})', 'int'),
    ('smapInit', 'Init', 0): ('smapInit_Init({obj})', 'void'),
    ('smapInit', 'getSize', 1): ('smapInit_getSize({obj}, {0})', 'int'),
    ('smapInit', 'getDataVersion', 2): ('smapInit_getDataVersion({obj}, {0}, {1})', 'int'),
    ('smapInit', 'getDataURL', 2): ('smapInit_getDataURL({obj}, {0}, {1})', 'String'),
    ('smapInit', 'getDataNo', 2): ('smapInit_getDataNo({obj}, {0}, {1})', 'int'),
    ('Downloader', 'Clear', 0): ('Downloader_Clear({obj})', 'void'),
    ('Downloader', 'GetData', 0): ('Downloader_GetData({obj})', 'byte[]'),
    ('Downloader', 'GetSize', 0): ('Downloader_GetSize({obj})', 'int'),
    ('Downloader', 'SetAPI', 1): ('Downloader_SetAPI({obj}, {0})', 'void'),
    ('Downloader', 'SetURL', 1): ('Downloader_SetURL({obj}, {0})', 'boolean'),
    ('Downloader', 'isDownload', 0): ('Downloader_isDownload({obj})', 'boolean'),
    ('BluetoothManajer', 'start', 0): ('BluetoothManajer_start({obj})', 'void'),
    ('BluetoothManajer', 'reset', 0): ('BluetoothManajer_reset({obj})', 'void'),
    ('BluetoothManajer', 'dispose', 0): ('BluetoothManajer_dispose({obj})', 'void'),
    ('BluetoothManajer', 'isConnect', 0): ('BluetoothManajer_isConnect({obj})', 'boolean'),
    ('BluetoothManajer', 'isServer', 0): ('BluetoothManajer_isServer({obj})', 'boolean'),
    ('BluetoothManajer', 'ReadStop', 1): ('BluetoothManajer_ReadStop({obj})', 'void'),
    ('BluetoothManajer', 'setData', 1): ('BluetoothManajer_setData({obj}, {0}, JLEN({0}))', 'void'),
    ('BluetoothManajer', 'getSendData', 0): ('BluetoothManajer_getSendData({obj})', 'byte[]'),
    ('BluetoothManajer', 'getReadDataSize', 0): ('BluetoothManajer_getReadDataSize({obj})', 'int'),
    ('BluetoothManajer', 'getData', 0): ('BluetoothManajer_getData({obj})', 'byte[]'),
    ('BluetoothManajer', 'clearData', 0): ('BluetoothManajer_clearData({obj})', 'void'),
    ('NewsData', 'checkDate', 1): ('NewsData_checkDate({obj}, {0})', 'boolean'),
    ('NewsData', 'getDataURL', 0): ('NewsData_getDataURL({obj})', 'String'),
    ('NewsData', 'getWebURL', 0): ('NewsData_getWebURL({obj})', 'String'),

    # String / StringBuilder
    ('String', 'length', 0): ('JStr_length({obj})', 'int'),
    ('String', 'equals', 1): ('JStr_equals({obj}, {0})', 'boolean'),
    ('String', 'split', 1): ('JStr_split({obj}, {0})', 'String[]'),
    ('String', 'toCharArray', 0): ('JStr_toCharArray({obj})', 'char[]'),
    ('String', 'trim', 0): ('JStr_trim({obj})', 'String'),
    ('String', 'startsWith', 1): ('JStr_startsWith({obj}, {0})', 'boolean'),
    ('String', 'substring', 2): ('JStr_substring({obj}, {0}, {1})', 'String'),
    ('StringBuilder', 'append', 1): ('JStrBuf_append({obj}, {0})', 'StringBuilder'),
    ('StringBuilder', 'toString', 0): ('JStrBuf_toString({obj})', 'String'),
}

STATIC = {
    ('Graphics2D', 'getInstance', 0): ('NULL', 'Graphics2D'),
    ('SoundEffect', 'getInstance', 0): ('NULL', 'SoundEffect'),
    ('BluetoothManajer', 'getInstance', 0): ('BluetoothManajer_getInstance()', 'BluetoothManajer'),
    ('BluetoothManajer', 'clearInstance', 0): ('BluetoothManajer_clearInstance()', 'void'),
    ('BluetoothManajer', 'readIntLE', 2): ('BluetoothManajer_readIntLE({0}, {1})', 'int'),
    ('BluetoothManajer', 'readShortLE', 2): ('BluetoothManajer_readShortLE({0}, {1})', 'int'),
    ('BluetoothManajer', 'u8', 1): ('BluetoothManajer_u8({0})', 'int'),
    ('Downloader', 'getInstance', 0): ('Downloader_getInstance()', 'Downloader'),
    ('PrivGameData', 'newGameDataInstance', 0): ('PrivGameData_newGameDataInstance()', 'GameData'),
    ('Utility', 'InttoString', 2): ('Utility_InttoString({0}, {1})', 'String'),
    ('Utility', 'writeDataFile', 4): ('Utility_writeDataFile({1}, {2})', 'boolean'),
    ('Utility', 'writeDataFile', 6): ('Utility_writeDataFileAt({0}, {1}, {2}, {3}, {4})', 'boolean'),
    ('Utility', 'checkFile', 2): ('Utility_checkFile({1})', 'boolean'),
    ('Utility', 'readDataRaw', 2): ('JCHK_NULL_IO(Utility_readDataRaw({1}))', 'byte[]'),
    ('Utility', 'readDataFile', 2): ('Utility_readDataFile({1})', 'byte[]'),
    ('Utility', 'readDataFile', 4): ('Utility_readDataFilePart({1}, {2}, {3})', 'byte[]'),
    ('Utility', 'deleteFile', 2): ('Utility_deleteFile({1})', 'boolean'),
    ('Utility', 'getPackPos', 3): ('Utility_getPackPos({0}, {1}, {2})', 'int'),
    ('Utility', 'http2data', 1): ('JStub_http2data({0})', 'byte[]'),
    ('Logue', 'StackTrace', 1): ('Logue_StackTrace("excecao no TCBManajer")', 'void'),
    ('Math', 'abs', 1): ('JMath_abs({0})', None),        # tipo = tipo do argumento
    ('Math', 'min', 2): ('JMath_min({0}, {1})', None),
    ('Math', 'max', 2): ('JMath_max({0}, {1})', None),
    ('Math', 'atan2', 2): ('atan2({0}, {1})', 'double'),
    ('Math', 'sin', 1): ('sin({0})', 'double'),
    ('Math', 'cos', 1): ('cos({0})', 'double'),
    ('Math', 'sqrt', 1): ('sqrt({0})', 'double'),
    ('Integer', 'parseInt', 1): ('JInteger_parseInt({0})', 'int'),
    ('String', 'valueOf', 1): ('JStr_valueOf({0})', 'String'),
    ('System', 'arraycopy', 5): ('JArray_copy({0}, {1}, {2}, {3}, {4})', 'void'),
    ('System', 'gc', 0): ('((void)0)', 'void'),
    ('Thread', 'sleep', 1): ('JThread_sleep({0})', 'void'),
}

# new X(...)
NEW = {
    ('StringTexture', 0): ('StringTexture_alloc()', 'StringTexture'),
    ('AndroidGLTexture', 0): ('AndroidGLTexture_alloc()', 'AndroidGLTexture'),
    ('Controller', 0): ('Controller_alloc()', 'Controller'),
    ('offscreen', 0): ('offscreen_alloc()', 'offscreen'),
    ('NewsData', 1): ('NewsData_alloc({0})', 'NewsData'),
    ('TCB', 0): ('TCB_alloc()', 'TCB'),
    ('ObjReq', 0): ('ObjReq_alloc()', 'ObjReq'),
    ('StringBuilder', 0): ('JStrBuf_new("")', 'StringBuilder'),
    ('StringBuilder', 1): ('JStrBuf_new({0})', 'StringBuilder'),
    ('String', 2): ('JStr_fromBytesJ({0}, {1})', 'String'),          # new String(bytes, charset)
    ('MediaPlayer', 0): ('NULL', 'MediaPlayer'),
    ('RuntimeException', 0): ('NULL', 'RuntimeException'),
}
