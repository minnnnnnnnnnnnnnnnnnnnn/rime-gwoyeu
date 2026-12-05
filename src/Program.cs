using System.Linq;
using System.Text.RegularExpressions;

class Program
{
	class CNS 
	{
		public CNS(string s) 
		{
			var ss = s.Split("-");
			a = int.Parse(ss[0]);
			b = int.Parse(ss[1], System.Globalization.NumberStyles.HexNumber);
		}
		public int a, b;
		public static bool operator==(CNS l, CNS r) => l.a == r.a && l.b == r.b ; 
		public static bool operator!=(CNS l, CNS r) => l.a != r.a || l.b != r.b ; 
	}
	class B 
	{
		public string be; // with tone
		public string gw;
		public string g2; // without tone
		public int    to;
	}
	class W 
	{
		public char   c;
		public CNS    cns;
		public int    uni;
		public string pho;
	}
	class A 
	{
		public CNS cns;
		public int uni;
	}
	static void Main(string[] args) 
	{
		const string ver = "0.1.1";
		const string schema_head = $"# \nschema: \n\tschema_id: gwoyeu \n\tname: 國語羅馬字 \n\tversion: \"{ver}\" \n\tauthor: \n\t\t- l <louishco303@gmail.com> \n\tdescription: 依全字庫資料與十九年十二月初版之上海商務印書館《國語羅馬字》所製。";
		const string dict_head = $"# ---至...為 YAML\n---\nname: gwoyeu\nversion: \"{ver}\"\nsort: by_weight\nuse_preset_vocabulary: true\n...";
		const string schema_engine = """
			engine:                    # 輸入引擎設定，即掛接組件的「處方」
			  processors:              # 一、這批組件處理各類按鍵消息
			    - ascii_composer       # ※ 處理西文模式及中西文切換
			    - recognizer           # ※ 與 matcher 搭配，處理符合特定規則的輸入碼，如網址、反查等
			    - key_binder           # ※ 在特定條件下將按鍵綁定到其他按鍵，如重定義逗號、句號爲候選翻頁鍵
			    - speller              # ※ 拼寫處理器，接受字符按鍵，編輯輸入碼
			    - punctuator           # ※ 句讀處理器，將單個字符按鍵直接映射爲文字符號
			    - selector             # ※ 選字處理器，處理數字選字鍵、上、下候選定位、換頁鍵
			    - navigator            # ※ 處理輸入欄內的光標移動鍵
			    - express_editor       # ※ 編輯器，處理空格、回車上屏、回退鍵等
			  segmentors:              # 二、這批組件識別不同內容類型，將輸入碼分段
			    - ascii_segmentor      # ※ 標識西文段落
			    - matcher              # ※ 標識符合特定規則的段落，如網址、反查等
			    - abc_segmentor        # ※ 標識常規的文字段落
			    - punct_segmentor      # ※ 標識句讀段落
			    - fallback_segmentor   # ※ 標識其他未標識段落
			  translators:             # 三、這批組件翻譯特定類型的編碼段爲一組候選文字
			    - echo_translator      # ※ 沒有其他候選字時，回顯輸入碼
			    - punct_translator     # ※ 轉換標點符號
			    - script_translator    # ※ 腳本翻譯器，用於拼音等基於音節表的輸入方案
			  filters:                 # 四、這批組件過濾翻譯的結果
			    - simplifier           # ※ 繁簡轉換
			    - uniquifier           # ※ 過濾重複的候選字，有可能來自繁簡轉換
			""" ; 
		const string schema_dict = "translator: \n  dictionary: gwoyeu " ; 
		const string schema_punct = """
			punctuator: 
			  import_preset: default
			""";
		string ph = File.ReadAllText("ph.txt");
		string u0 = File.ReadAllText("bmp.txt");
		string u2 = File.ReadAllText("2.txt");
		string u3 = File.ReadAllText("3.txt");
		string uf = File.ReadAllText("15.txt");
		string bb = File.ReadAllText("bpmf.txt");
		string pin1 = File.ReadAllText("p1.txt");
		List<W> pl = [];
	    List<A> ul = [];
	    List<B> pi = [];
		Regex iiiii = new("i"), uuuuu = new("u");
		foreach(var a in pin1.Split("\n")) 
		{
			if(a == "") break;
			var aa = a.Split("\t");
			int ttt = 0 ; 
			if( !int.TryParse( aa[2][^1].ToString() , out ttt ) ) ttt = 1 ; 
			string g = aa[0];
			g = g.Replace("ˊ", null) ; 
			g = g.Replace("ˇ", null) ; 
			g = g.Replace("ˋ", null) ; 
			g = g.Replace("˙", null) ; 
			foreach(var bbb in bb.Split("\n")) 
			{
				if(bbb == "" ) continue;
				var bbbb = bbb.Split("\t");
				g = Regex.Replace(g, bbbb[0], bbbb[1]) ; 
			}
			string s = Regex.Match(g, "^[^aeiouy]*(?=[aeiouy])").ToString(), y = Regex.Match(g, "[aeiouy].*").ToString();
			switch(ttt) 
			{
				case 1:
					if( g[0] == 'm' || g[0] == 'n' || g[0] == 'l' || g[0] == 'r' ) g = g.Insert(1, "h");
					break;
				case 2:
					if( g[0] == 'm' || g[0] == 'n' || g[0] == 'l' || g[0] == 'r' ) break;
					else if(y == "i" || y == "u") g = g.Replace("i", "yi").Replace("u", "wu");
					else if(y[0] == 'i') g = iiiii.Replace(g, "y", 1);
					else if(y[0] == 'u') g = uuuuu.Replace(g, "w", 1);
					else g = Regex.Replace(g, "(?<=[aeiouy])[^aeiouy]*$", "r$&");
					break;
				case 3:
					if(Regex.Count(g, "[aeiouy]") == 1) g = Regex.Replace(g, "[aeiouy]", "$&$&") ; 
					else if(y == "ei" || y == "ou" || y == "ie" || y == "uo" ) g = Regex.Replace(g, "[eo]", "$&$&") ; 
					else if(y[0] == 'i') g = iiiii.Replace(g, "e", 1);
					else if(y[0] == 'u') g = uuuuu.Replace(g, "o", 1);
					else g = Regex.Replace(g, "(i)|(u)(?=[^aeiouy]*$)", x => x.Value == "i" ? "e" : "o") ; 
					if(s == "" && y[0] == 'i') 
					{
						if(g == "iee") g = "ee";
						if(g == "iing") g = "ing";
						g = 'y' + g ;
					}
					if(s == "" && y[0] == 'u') 
					{
						if(g == "uoo") g = "oo";
						g = 'w' + g ;
					}
					break;
				case 4:
					if( y.Length > 1 && y != "iu" && Regex.IsMatch(y, "((i|u|n|g|l)$)") ) g = Regex.Replace(g, "(i|u|n|g|l)$", x => 
							  x.Value switch { "i" => "y", "u" => "w",  "n" => "nn", "g" => "q", "l" => "ll", _ => "h" } );
					else g = g + 'h' ; 
					if(s == "" && y[0] == 'i') 
					{
						if(Regex.Count(y, "[aeiouy]") > 1)g = 'y' + g[1..] ;
						else g = 'y' + g;
					}
					if(s == "" && y[0] == 'u') 
					{
						if(Regex.Count(y, "[aeiouy]") > 1)g = 'w' + g[1..] ;
						else g = 'w' + g;
					}
					break;
				case 5:
				default:
					break;
			}
			pi.Add( new B
				{
					be = aa[0], 
					to = ttt, 
					g2 = aa[2], 
					gw = g
				}) ; 
		}
		foreach(var t in ph.Split("\n"))
		{
			if(t == "") break;
			string po = "";
			foreach(var ppp in pi)
			{
				if(ppp.be == t.Split("\t")[1]) po = ppp.gw;
			}
			pl.Add(new W 
				{
					c = '\0', 
					cns = new CNS(t.Split("\t")[0]), 
					uni = -1, 
					pho = po
				});
		}
		foreach(var t in u0.Split("\n"))
		{
			if(t == "") break;
			ul.Add( new A
				{ 
					cns = new CNS(t.Split("\t")[0]) , 
					uni = int.Parse( t.Split("\t")[1] , System.Globalization.NumberStyles.HexNumber ) 
				} );
		}
		foreach(var t in u2.Split("\n"))
		{
			if(t == "") break;
			ul.Add( new A
				{ 
					cns = new CNS(t.Split("\t")[0]) , 
					uni = int.Parse( t.Split("\t")[1] , System.Globalization.NumberStyles.HexNumber ) 
				} );
		}
		foreach(var t in u3.Split("\n"))
		{
			if(t == "") break;
			ul.Add( new A
				{ 
					cns = new CNS(t.Split("\t")[0]) , 
					uni = int.Parse( t.Split("\t")[1] , System.Globalization.NumberStyles.HexNumber ) 
				} );
		}
		foreach(var t in uf.Split("\n"))
		{
			if(t == "") break;
			ul.Add( new A
				{ 
					cns = new CNS(t.Split("\t")[0]) , 
					uni = int.Parse( t.Split("\t")[1] , System.Globalization.NumberStyles.HexNumber ) 
				} );
		}
		for( int i = 0 ; i < pl.Count ; ++ i ) 
		{
			foreach(var u in ul)
			{
				if(u.cns == pl[i].cns)
				{
					pl[i].uni = u.uni ; 
					break;
				}
			}
		}
		using StreamWriter sc = File.CreateText("../gwoyeu.schema.yaml");
		{
			sc.WriteLine(schema_head.Replace("\t", "  ")); 
			sc.WriteLine(schema_engine); 
			sc.WriteLine(schema_dict); 
			sc.WriteLine(schema_punct); 
		}
		using StreamWriter di = File.CreateText("../gwoyeu.dict.yaml");
		{
			di.WriteLine(dict_head); 
			foreach(var a in pl) 
			{
				di.WriteLine($"{char.ConvertFromUtf32(a.uni)}\t{a.pho}");
			}
		}
	}
}
