#include <print>
#include <regex>
#include <string>
#include <vector>
#include <thread>
#include <fstream>
#include <charconv>
#include <functional>
#include <unordered_map>

#define VERSION "0.1.2"

namespace
{
    struct CNS
    {
        CNS(std::string_view s)
        {
            const size_t pos = s.find('-');
            std::from_chars(s.cbegin(), s.cbegin() + pos, a);
            std::from_chars(s.cbegin() + pos + 1, s.cend(), b, 16);
        }

        int a = -1, b = -1;

        bool operator==(const CNS &other) const noexcept
        {
            return a == other.a && b == other.b;
        }

        struct Hash
        {
            std::size_t operator()(const CNS &cns) const noexcept
            {
                const std::uint64_t combined = (static_cast<std::uint64_t>(cns.a) << 32) | static_cast<std::uint32_t>(cns.b);
                return std::hash<std::uint64_t>{}(combined);
            }
        };
    };

    struct B
    {
        void trans_to() // transform gw to correct tone
        {
            std::smatch sm;
            const std::size_t fvp = gw.find_first_of("aeiouy");
            const std::string_view s(gw.c_str(), fvp);
            const std::string y(gw.c_str() + fvp);
            switch (to)
            {
                case 1:
                    if (gw[0] == 'm' || gw[0] == 'n' || gw[0] == 'l' || gw[0] == 'r') gw.insert(1, "h");
                    break;
                case 2:
                    if (gw[0] == 'm' || gw[0] == 'n' || gw[0] == 'l' || gw[0] == 'r') break;
                    if (y == "i") gw = gw.replace(gw.find('i'), 1, "yi");
                    else if (y == "u") gw = gw.replace(gw.find('u'), 1, "wu");
                    else if (y[0] == 'i') gw = gw.replace(gw.find('i'), 1, "y");
                    else if (y[0] == 'u') gw = gw.replace(gw.find('u'), 1, "w");
                    else gw = std::regex_replace(gw, std::regex("([aeiouy])([^aeiouy]*$)"), "$1r$2");
                    break;
                case 3:
                    if (gw.find_first_of("aeiouy") != std::string::npos && gw.find_first_of("aeiouy") == gw.find_last_of("aeiouy")) gw = std::regex_replace(gw, std::regex("[aeiouy]"), "$&$&");
                    else if (y == "ei" || y == "ie" )
                        gw = gw.insert(gw.find('e'), "e");
                    else if (y == "ou" || y == "uo")
                        gw = gw.insert(gw.find('o'), "o");
                    else if (y[0] == 'i') gw = gw.replace(gw.find('i'), 1, "e");
                    else if (y[0] == 'u') gw = gw.replace(gw.find('u'), 1, "o");
                    else
                    {
                        gw = std::regex_replace(gw, std::regex("i(?=[^aeiouy]*$)"), "e");
                        gw = std::regex_replace(gw, std::regex("u(?=[^aeiouy]*$)"), "o");
                    }
                    if (s.empty() && y[0] == 'i')
                    {
                        if (gw == "iee") gw = "ee";
                        if (gw == "iing") gw = "ing";
                        gw = 'y' + gw;
                    }
                    if (s.empty() && y[0] == 'u')
                    {
                        if (gw == "uoo") gw = "oo";
                        gw = 'w' + gw;
                    }
                    break;
                case 4:
                    if (y.length() > 1 && y != "iu")
                    {
                        switch (y.back())
                        {
                            case 'i':
                                gw = gw.replace(gw.size() - 1, 1, "y");
                                break;
                            case 'u':
                                gw = gw.replace(gw.size() - 1, 1, "w");
                                break;
                            case 'n':
                                gw = gw.replace(gw.size() - 1, 1, "nn");
                                break;
                            case 'g':
                                gw = gw.replace(gw.size() - 1, 1, "q");
                                break;
                            case 'l':
                                gw = gw.replace(gw.size() - 1, 1, "ll");
                                break;
                            default:
                                gw += 'h';
                                break;
                        }
                    }
                    else gw += 'h';
                    if (s.empty() && y[0] == 'i')
                    {
                        if (y.find_first_of("aeiouy") < y.find_last_of("aeiouy")) gw = gw.replace(0, 1, "y");
                        else gw = 'y' + gw;
                    }
                    if (s.empty() && y[0] == 'u')
                    {
                        if (y.find_first_of("aeiouy") < y.find_last_of("aeiouy")) gw = gw.replace(0, 1, "w");
                        else gw = 'w' + gw;
                    }
                    break;
                case 5:
                default:
                    break;
            }
        }

        std::string be, gw, g2;
        int to = 0;
    };

    struct W
    {
        W(const std::string_view cc, const std::string_view cn, const int un,
          const std::string_view ph)
            : c(cc), cns(cn), uni(un), pho(ph)
        {
        }

        void set_c() // set c by uni
        {
            c.reserve(4);
            if (uni < 0)
            {
                std::println(stderr, "invalid unicode: {:X}", uni);
                return;
            }
            if (uni < 0x80)
            {
                c = static_cast<char>(uni);
            }
            else if (uni < 0x0800)
            {
                c += static_cast<char>((uni >> 6) & 0x1f | 0xc0);
                c += static_cast<char>(uni & 0x3f | 0x80);
            }
            else if (uni < 0x10000)
            {
                c += static_cast<char>((uni >> 12) & 0x0f | 0xe0);
                c += static_cast<char>((uni >> 6) & 0x3f | 0x80);
                c += static_cast<char>(uni & 0x3f | 0x80);
            }
            else if (uni < 0x110000)
            {
                c += static_cast<char>((uni >> 18) & 0x07 | 0xf0);
                c += static_cast<char>((uni >> 12) & 0x3f | 0x80);
                c += static_cast<char>((uni >> 6) & 0x3f | 0x80);
                c += static_cast<char>(uni & 0x3f | 0x80);
            }
            else std::println(stderr, "invalid unicode: {:X}", uni);
        }

        std::string c;
        CNS cns;
        int uni = 0;
        std::string pho;
    };

    std::vector<W> v;
    std::array<B, 1500> pa;
    std::unordered_multimap<CNS, W *, CNS::Hash> cm;

    void rbp()
    {
        std::ifstream bpm;
        bpm.open("src/bpmf.txt");
        struct rsp_s { std::regex r; std::string s;};
        std::array<rsp_s, 50> rsp;
        int i = 0 ;
        std::string a;
        while (std::getline(bpm, a))
        {
            if (a.empty()) continue;
            rsp[i] = rsp_s{ .r = std::regex(a.substr(0, a.find('\t'))), .s = a.substr(a.find('\t') + 1) };
            ++i;
        }
        std::ranges::for_each(pa, [&rsp](B &pp)
        {
            pp.gw = pp.be;
            for (const auto &[r, s] : rsp)
            {
                pp.gw = std::regex_replace(pp.gw, r, s);
            }
        });
    }

    void rph()
    {
        std::ifstream ph;
        ph.open("src/ph.txt");
        std::string a;
        while (std::getline(ph, a))
        {
            if (a.empty()) continue;
            v.emplace_back("", a.substr(0, a.find('\t')), 0, a.substr(a.find('\t') + 1));
        }
        for (auto &vv: v)
        {
            cm.insert({vv.cns, &vv});
        }
    }

    void ru0()
    {
        std::ifstream u0;
        u0.open("src/bmp.txt");
        std::string a;
        while (std::getline(u0, a))
        {
            if (a.empty()) continue;
            CNS aa(a.substr(0, a.find('\t')));
            auto [er1, er2] = cm.equal_range(aa);
            for (auto it = er1; it != er2; ++it)
            {
                it->second->uni = std::stoi(a.substr(a.find('\t') + 1), nullptr, 16);
            }
        }
    }

    void ru2()
    {
        std::ifstream u2;
        u2.open("src/2.txt");
        std::string a;
        while (std::getline(u2, a))
        {
            if (a.empty()) continue;
            CNS aa(a.substr(0, a.find('\t')));
            auto [er1, er2] = cm.equal_range(aa);
            for (auto it = er1; it != er2; ++it)
            {
                it->second->uni = std::stoi(a.substr(a.find('\t') + 1), nullptr, 16);
            }
        }
    }

    void ru3()
    {
        std::ifstream u3;
        u3.open("src/3.txt");
        std::string a;
        while (std::getline(u3, a))
        {
            if (a.empty()) continue;
            CNS aa(a.substr(0, a.find('\t')));
            auto [er1, er2] = cm.equal_range(aa);
            for (auto it = er1; it != er2; ++it)
            {
                it->second->uni = std::stoi(a.substr(a.find('\t') + 1), nullptr, 16);
            }
        }
    }

    void ru15()
    {
        std::ifstream u15;
        u15.open("src/15.txt");
        std::string a;
        while (std::getline(u15, a))
        {
            if (a.empty()) continue;
            CNS aa(a.substr(0, a.find('\t')));
            auto [er1, er2] = cm.equal_range(aa);
            for (auto it = er1; it != er2; ++it)
            {
                it->second->uni = std::stoi(a.substr(a.find('\t') + 1), nullptr, 16);
            }
        }
    }

    void rp1()
    {
        std::ifstream p1;
        p1.open("src/p1.txt");
        std::string a;
        int i = 0;
        while (std::getline(p1, a))
        {
            if (a.empty()) continue;
            const std::string aaa = a.substr(a.find('\t', a.find('\t') + 1) + 1);
            const std::string aa = aaa.substr(0, aaa.find('\t'));
            const std::string bb = a.substr(0, a.find('\t'));
            const bool num = aa[aa.size() - 1] > '0' && aa[aa.size() - 1] < '6';
            pa[i] =
                    B{
                        .be = a.substr(2 * (aa[aa.size() - 1] == '5'), a.find('\t') - 2 * num),
                        .g2 = aa.substr(0, aa.size() - num),
                        .to = num ? aa[aa.size() - 1] - '0' : 1
                    };
            ++i;
        }
    }

    void sph()
    {
        for (W &vv: v)
        {
            for (const B &bb: pa)
            {
                if (vv.pho == bb.be) vv.pho = bb.gw;
                else if (vv.pho.starts_with("˙"))
                {
                    if (bb.to == 5 && vv.pho.subview(2) == bb.be) vv.pho = bb.gw;
                }
                else if (bb.to > 1 && bb.to < 5)
                {
                    if (vv.pho.subview(0, vv.pho.size() - 2) == bb.be)
                    {
                        std::unordered_map<std::string_view, int> tone(
                            {
                                {"ˊ", 2},
                                {"ˇ", 3},
                                {"ˋ", 4},
                            });
                        if (const auto to = tone.find(vv.pho.subview(vv.pho.size() - 2)); to != tone.end() && to->second == bb.to)
                        {
                            vv.pho = bb.gw;
                        }
                    }
                }
            }
        }
    }
}

int main()
{
    constexpr const char *schema_head = "# Rime schema \n# encoding: utf-8 \n\n"
            "schema: \n"
            "  schema_id: gwoyeu \n"
            "  name: 國語羅馬字 \n"
            "  version: \"{}\" \n"
            "  author: \n"
            "    - l <louishco303@gmail.com> \n"
            "  description: 依全字庫資料與趙元任國語羅馬字所製。";
    constexpr const char *dict_head = "# Rime dictionary \n# encoding: utf-8 \n# ---至...為 YAML\n---\nname: gwoyeu\nversion: \"{}\"\nsort: by_weight\nuse_preset_vocabulary: true\n...";
    constexpr const char *schema_engine =
            "engine:                    # 輸入引擎設定，即掛接組件的「處方」\n"
            "  processors:              # 一、這批組件處理各類按鍵消息\n"
            "    - ascii_composer       # ※ 處理西文模式及中西文切換\n"
            "    - recognizer           # ※ 與 matcher 搭配，處理符合特定規則的輸入碼，如網址、反查等\n"
            "    - key_binder           # ※ 在特定條件下將按鍵綁定到其他按鍵，如重定義逗號、句號爲候選翻頁鍵\n"
            "    - speller              # ※ 拼寫處理器，接受字符按鍵，編輯輸入碼\n"
            "#    - punctuator           # ※ 句讀處理器，將單個字符按鍵直接映射爲文字符號\n"
            "    - selector             # ※ 選字處理器，處理數字選字鍵、上、下候選定位、換頁鍵\n"
            "    - navigator            # ※ 處理輸入欄內的光標移動鍵\n"
            "    - fluid_editor         # ※ 句式編輯器，用於以空格斷詞、回車上屏的【注音】、【語句流】等輸入方案，替換 express_editor，也可以寫作 fluency_editor\n"
            "  segmentors:              # 二、這批組件識別不同內容類型，將輸入碼分段\n"
            "    - ascii_segmentor      # ※ 標識西文段落\n"
            "    - matcher              # ※ 標識符合特定規則的段落，如網址、反查等\n"
            "    - abc_segmentor        # ※ 標識常規的文字段落\n"
            "#    - punct_segmentor      # ※ 標識句讀段落\n"
            "    - fallback_segmentor   # ※ 標識其他未標識段落\n"
            "  translators:             # 三、這批組件翻譯特定類型的編碼段爲一組候選文字\n"
            "    - echo_translator      # ※ 沒有其他候選字時，回顯輸入碼\n"
            "#    - punct_translator     # ※ 轉換標點符號\n"
            "    - script_translator    # ※ 腳本翻譯器，用於拼音等基於音節表的輸入方案\n"
            "  filters:                 # 四、這批組件過濾翻譯的結果\n"
            "    - simplifier           # ※ 繁簡轉換\n"
            "    - uniquifier           # ※ 過濾重複的候選字，有可能來自繁簡轉換 ";
    constexpr const char *schema_dict = "translator: \n  dictionary: gwoyeu ";
    constexpr const char *schema_punct =
            "punctuator: \n"
            "  import_preset: default";
    constexpr const char *schema_speller =
            "speller: \n"
            "  alphabet: abcdefghijklmnopqrstuvwxyz[];',.\n"
            "  delimiter: \" \"";
    constexpr const char *dict_punct = "，\t,\n"
            "。\t.\n"
            "：\t..\n"
            "、\t'\n"
            "？\ts.\n"
            "！\tc.\n"
            "¿\t.s\n"
            "¡\t.c\n"
            "¡\t.v\n"
            "─\tee,\n"
            "．\t,.\n"
            "；\t.,\n"
            "「\t,,\n"
            "」\t,v\n"
            "「\t[\n"
            "」\t]\n"
            "…\t...\n"
            "《\t,,,\n"
            "》\t..c\n"
            "『\t[[\n"
            "』\t]]\n"
            "（\t,g\n"
            "）\t,gg\n"
            "§\t],ss\n"
    ;
    v.reserve(72500);
    std::thread p1(rp1);
    std::thread ph(rph);
    ph.join();
    std::thread u0(ru0);
    std::thread u2(ru2);
    std::thread u3(ru3);
    std::thread uf(ru15);
    u0.join();
    u2.join();
    u3.join();
    uf.join();
    p1.join();
    rbp();
    std::array<std::thread, pa.size()> pat;
    for (int i = 0; i < pa.size(); ++i)
    {
        pat[i] = std::thread([i] { pa[i].trans_to(); });
    }
    std::ranges::for_each(pat, [](auto &p) { p.join(); });
    sph();
    std::ranges::for_each(v, [](W &vv) { vv.set_c(); });
    if (std::FILE *gs{std::fopen("gwoyeu.schema.yaml", "w")})
    {
        std::println(gs, schema_head, VERSION);
        std::println(gs, schema_engine);
        std::println(gs, schema_dict);
        std::println(gs, schema_speller);
        // std::println(gs, schema_punct);
    }
    if (std::FILE *gd{std::fopen("gwoyeu.dict.yaml", "w")})
    {
        std::println(gd, dict_head, VERSION);
        std::println(gd, dict_punct);
        for (const W &vv: v)
        {
            std::println(gd, "{}\t{}", vv.c, vv.pho);
        }
    }
}
