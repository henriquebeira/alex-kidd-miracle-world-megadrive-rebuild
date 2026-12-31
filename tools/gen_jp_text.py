import os, json
jp=open(os.path.expanduser('~/workspace/user/files/Alex_Kidd_no_Miracle_World__Japan.sms'),'rb').read()
def decomp(rom,off):
    planes=[]; i=off
    for p in range(4):
        out=bytearray()
        while True:
            a=rom[i]; i+=1
            if a==0: break
            n=a&0x7f
            if a&0x80: out+=rom[i:i+n]; i+=n
            else: out+=bytes([rom[i]])*n; i+=1
        planes.append(bytes(out))
    return planes
pl=decomp(jp,0x17346)  # fonte hiragana original (52 tiles, cc-ff)
hira='あいうえおかきくけこさしすせそたちつてとなにぬねのはひふへほまみめもやゆよらるれろわをんっょゃ゛゜り。'
assert len(hira)==51
glyphs={}  # char -> 8 bytes 1bpp (bit=traco)
glyphs[' ']=bytes(8)
for t,c in enumerate(hira):
    rows=bytearray()
    for y in range(8):
        b=0
        for x in range(8):
            v=sum(((pl[p][t*8+y]>>(7-x))&1)<<p for p in range(4))
            if v==1: b|=1<<(7-x)
        rows.append(b)
    glyphs[c]=bytes(rows)
# katakana/kanji redesenhados 8x8 no mesmo estilo (nao extraidos)
extra={
'ア':["01111110","00000110","00001100","00011000","00010000","00010000","00010000","00100000"],
'レ':["01000000","01000000","01000000","01000000","01000010","01000100","01011000","01110000"],
'ク':["00010000","00010000","01111110","01000100","10000100","00000100","00001000","00010000"],
'ラ':["01111110","00000000","01111100","00000100","00001000","00010000","00100000","01000000"],
'ダ':["01111110","00000100","01111100","00000100","00001000","00100000","01000000","10000000"],
'シ':["00100000","00001000","00000010","00000000","00000001","01000010","00111100","00000000"],
'ン':["00100000","00001000","00000010","00000000","00000001","01000010","00111100","00000000"],
'ニ':["01111110","00000000","00000000","00000000","00000000","00000000","01111110","00000000"],
'バ':["01000010","01000010","01111110","01000010","01000010","01000010","01000010","00000000"],
'ナ':["01111110","00010000","00010000","01111100","00010100","00010010","00010001","00010000"],
'ー':["00000000","00000000","00000000","01111110","00000000","00000000","00000000","00000000"],
'デ':["01111110","00000100","00001000","00010000","00100000","01000000","10000000","00000000"],
'ィ':["00000000","00100100","00011000","00100100","01000010","00000000","00000000","00000000"],
'プ':["01111110","00010000","00010000","01111100","00010000","00010000","00010000","00000000"],
'日':["00111100","00100010","00100010","00111110","00100010","00100010","00111100","00000000"],
'本':["00010000","00010000","01111110","00101010","01010010","10010001","00010000","00010000"],
'イ':["00010000","00100000","01000000","01111110","00010000","00010000","00010000","00010000"],
'ル':["01000010","01000010","01000010","01000010","01000100","01001000","00110000","00000000"],
'ス':["01111110","00000100","00001000","00010000","00101000","01000100","10000010","00000000"],
'ム':["00010000","00101000","01000100","01111110","00010000","00101000","01000100","10000010"],
'フ':["01111110","00000100","00001000","00010000","00100000","01000000","10000000","00000000"],
'サ':["00010000","01111110","00010100","00010010","00010001","00010000","00010000","00000000"],
'語':["01110111","01010101","01110111","01010010","01110111","01010100","01110100","00000000"],
'ロ':["00000000","01111110","01000010","01000010","01000010","01000010","01000010","01111110"],
}
for c,rows in extra.items():
    glyphs[c]=bytes(int(r,2) for r in rows)
chars=list(glyphs.keys())
code={c:i+1 for i,c in enumerate(chars)}
def enc(s):
    return ''.join('\\x%02x'%code[c] for c in s)
texts={
 'JP_LOJA_BEMVINDO':'いらっしゃいませ。おすきなものを どうぞ。',
 'JP_LOJA_SEM_DINHEIRO':'おかねが たりないようですね。',
 'JP_LOJA_OBRIGADO':'ありがとうございました。',
 'JP_LOJA_ESGOTADO':'うりきれました。',
 'JP_BATALHA_GUIA1':'おんがくがとまるまでに ぐう ちょき ぱあ',
 'JP_BATALHA_GUIA2':'のうち ひとつを えらんで ください。',
 'JP_RODADA_EMPATE':'あいこだ。',
 'JP_RODADA_SORTE':'うんのいいやつめ。',
 'JP_RODADA_CHEFE_PERDE':'くそっ。おれさまのまけだ。',
 'JP_RODADA_CHEFE_GANHA':'おれさまの かちだ。おもいしったか。',
 'JP_BATALHA_PERDIDA':'かくごするがいい。',
 'JP_CHEFE_LUTA1':'こうなったら しかたがない。',
 'JP_CHEFE_LUTA2':'これでもくらえー。',
 'JP_IDIOMA':'にほんご',
 'JP_OWARI':'おわり。',
 'JP_ALEX':'アレク',
}
# textos com dakuten separado igual original: converter が->か゛ etc.
def sep(s):
    m={'が':'か゛','ぎ':'き゛','ぐ':'く゛','げ':'け゛','ご':'こ゛','ざ':'さ゛','じ':'し゛','ず':'す゛','ぜ':'せ゛','ぞ':'そ゛','だ':'た゛','ぢ':'ち゛','づ':'つ゛','で':'て゛','ど':'と゛','ば':'は゛','び':'ひ゛','ぶ':'ふ゛','べ':'へ゛','ぼ':'ほ゛','ぱ':'は゜','ぴ':'ひ゜','ぷ':'ふ゜','ぺ':'へ゜','ぽ':'ほ゜','グ':'ク゛','ブ':'フ゛','ズ':'ス゛','ジ':'シ゛','ド':'ト゛','ゴ':'コ゛','ビ':'ヒ゛','ベ':'ヘ゛','ボ':'ホ゛'}
    return ''.join(m.get(c,c) for c in s)
arrays={
 'JP_NURARI':['アレクよ よくきた。おまえは おさないとき わるもの','に さらわれた ラダクシアンの おうじじゃ。','みやこは いま じゃんけんだいおうに あらされて','おる。 はやく ききを すくうのじゃ。 おまえに','これを やろう。'],
 'JP_ANCIAO':['おお ラダクシアンの おうじ アレクよ。よくぞ','ごぶじで。あなたの あにうえは ラダクシアン','のおしろに とらわれているとききます。あのかたを','おすくいできるのは あなただけです。'],
 'JP_EGLE':['ありがとう アレク。 げっこうせきの ニバナは','ニバーナおうこくにある。 じゃんけんだいおうの','まのてがのびないうちに はやく いってくれ。 し','んしょは このしろのなかにあるから もっていくがいい。','そして みんなを すくってくれ。'],
 'JP_REI':['おお アレクよ すまぬ。 げっこうせきの ニバナ','を ぬすまれてしまった。 おうかんは ディープ','こ にある。 このいしを もっていくがよい。'],
 'JP_REI_SEM_CARTA':['おまえに ようはない。たちさるがよい。'],
 'JP_LORA':['ありがとう アレク。 おかあさまも ぶじで','いらっしゃいます。 どうか おうかんのちからで','ラダクシアンの ひとびとを すくってあげて','ください。'],
 'JP_GOSEKA':['おれさまは だいおうさまの だいいちの こぶん','ぱあぷりん だ。 じゃんけん さんぼん しょ','うぶに かったら ここを とおしてやろう。'],
 'JP_CHOKKINNA':['おれさまは だいおうさまの だいに の こぶん','ちょっきんな だ。 じゃんけん さんぼん しょ','うぶに かったら ここを とおしてやろう。'],
 'JP_PARPLIN':['おれさまは だいおうさまの だいさんの こぶん','ぐうすか だ。 じゃんけん さんぼん しょう','ぶに かったら ここを とおしてやろう。'],
 'JP_JANKEN':['よくぞここまできたな。 しかし これまでだ。','おれと じゃんけん さんぼんしょうぶを やって','もし まけたら おまえを いしにしてやる。'],
 # final extraido da ROM japonesa (0x1f73e), so quebrado em linhas
 'JP_FINAL':['アレクの かつやくで','じゃんけんだいおうは たおれ','ラダクシアンに へいわが','もどった。','たいかんしきは ぶじ','おこなわれ イグルは','ラダクシアンの おうと なった。','いしにされた ひとびとは','おうかんの ちからで','もとの すがたに もどった。','アレクは ブロッけんが','みんなの やくに たったことを','とても うれしく おもった。','しかし わるものは これで','ほろんだのだろうか。','アレクは ちち サンダーおうの','ゆくえが しれないことに','ふあんを おぼえずには','いられなかった。'],
 # stage select e recurso nosso: nomes em hiragana
 'JP_STAGE':['すてーじ せれくと えたーなる','すてーじ せれくと えたーなる','すてーじ せれくと ふあそム','すてーじ せれくと なムい','すてーじ せれくと ふあそム','すてーじ せれくと なムい','すてーじ せれくと まうんと けーぶ','すてーじ せれくと ぶらっくうっず','すてーじ せれくと りばー','すてーじ せれくと びんごー','すてーじ せれくと らだくしあん','すてーじ せれくと らだくしあん','すてーじ せれくと すわんぷ','すてーじ せれくと にばーな','すてーじ せれくと にばーな','すてーじ せれくと じゃんけん','すてーじ せれくと くらっぐ れいく'],
}
# nota: nomes dos chefes no original JP sao os das linhas acima (ぱあぷりん=Gooseka etc. conforme ordem das mensagens)
with open('src/jp_text.h','w') as f:
    f.write('#ifndef JP_TEXT_H\n#define JP_TEXT_H\n#include <genesis.h>\n')
    f.write('extern u8 idiomaJapones;\n')
    f.write('#define JP_TILE_BASE (TILE_USER_INDEX + 700)\n')
    f.write('void jpCarregarFonte(u8 corFundo);\nvoid jpDesenharTexto(const char *str, u16 x, u16 y);\nvoid showIdiomaSelect(void);\n')
    for k in texts: f.write(f'extern const char {k}[];\n')
    for k,v in arrays.items(): f.write(f'extern const char *{k}[{max(10,len(v))}];\n')
    f.write(f'#define JP_FINAL_LINHAS {len(arrays[chr(39)+"JP_FINAL"+chr(39)]) if False else 19}\n')
    f.write('#endif\n')
with open('src/jp_text.c','w') as f:
    f.write('#include "jp_text.h"\n\nu8 idiomaJapones = 0;\n\n')
    f.write('/* Fonte hiragana extraida da ROM japonesa (tiles cc-ff);\n * katakana/kanji redesenhados 8x8 no mesmo estilo. */\n')
    f.write(f'static const u8 jpGlifos[{len(chars)}][8] = {{\n')
    for c in chars:
        f.write('    {'+','.join('0x%02X'%b for b in glyphs[c])+'},\n')
    f.write('};\n\n')
    f.write('''void jpCarregarFonte(u8 corFundo)
{
    u16 t, r, s;
    for (t = 0; t < (u16)sizeof(jpGlifos) / 8; t++)
    {
        u32 buf[8];
        for (r = 0; r < 8; r++)
        {
            u32 row = 0;
            for (s = 0; s < 8; s++)
            {
                u32 pix = (jpGlifos[t][r] & (0x80 >> s)) ? 0xF : corFundo;
                row |= pix << ((7 - s) * 4);
            }
            buf[r] = row;
        }
        VDP_loadTileData(buf, JP_TILE_BASE + t, 1, CPU);
    }
}

void jpDesenharTexto(const char *str, u16 x, u16 y)
{
    u16 i = 0;
    while (str[i])
    {
        u8 c = (u8)str[i];
        if (c >= 1 && c <= (u8)(sizeof(jpGlifos) / 8))
            VDP_setTileMapXY(BG_B, TILE_ATTR_FULL(PAL3, TRUE, FALSE, FALSE, JP_TILE_BASE + c - 1), x + i, y);
        i++;
    }
}

void showIdiomaSelect(void)
{
    u16 botoes, ant = 0, novos;
    u8 sel = 0, desenhado = 0xFF;
    VDP_clearPlane(BG_A, TRUE);
    VDP_clearPlane(BG_B, TRUE);
    VDP_setHorizontalScroll(BG_A, 0);
    VDP_setVerticalScroll(BG_A, 0);
    VDP_setHorizontalScroll(BG_B, 0);
    VDP_setVerticalScroll(BG_B, 0);
    jpCarregarFonte(0);
    while (TRUE)
    {
        if (sel != desenhado)
        {
            desenhado = sel;
            VDP_clearPlane(BG_B, TRUE);
            VDP_drawTextBG(BG_B, sel == 0 ? "> ENGLISH" : "  ENGLISH", 14, 12);
            VDP_drawTextBG(BG_B, sel == 1 ? ">" : " ", 14, 14);
            jpDesenharTexto(JP_IDIOMA, 16, 14);
        }
        botoes = JOY_readJoypad(JOY_1);
        novos = botoes & (u16)~ant;
        ant = botoes;
        if (novos & (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT))
            sel ^= 1;
        if (novos & (BUTTON_START | BUTTON_A | BUTTON_B | BUTTON_C))
            break;
        VDP_waitVBlank(TRUE);
        SYS_doVBlankProcessEx(ON_VBLANK);
    }
    idiomaJapones = sel;
    /* Espera soltar o botao p/ o START nao vazar p/ o titulo */
    while (JOY_readJoypad(JOY_1) & (BUTTON_START | BUTTON_A | BUTTON_B | BUTTON_C))
    {
        VDP_waitVBlank(TRUE);
        SYS_doVBlankProcessEx(ON_VBLANK);
    }
}

''')
    for k,v in texts.items():
        f.write(f'const char {k}[] = "{enc(sep(v))}";\n')
    for k,lines in arrays.items():
        f.write(f'const char *{k}[{max(10,len(lines))}] = {{\n')
        for i in range(max(10,len(lines))):
            v=lines[i] if i<len(lines) else ''
            f.write(f'    "{enc(sep(v))}",\n')
        f.write('};\n')
print('glyphs',len(chars))
