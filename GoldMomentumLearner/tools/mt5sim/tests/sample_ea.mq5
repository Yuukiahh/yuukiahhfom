//+------------------------------------------------------------------+
//|                                                    sample_ea.mq5 |
//| mt5sim self test: a small EA that follows the coding contract of |
//| DESIGN_SPEC sec 13 and exercises the API of sec 14. Every check  |
//| prints "SMP|PASS|name" or "SMP|FAIL|name|detail"; at the end     |
//| "SMP|DONE|pass=N fail=M" (tests/run_tests.sh evaluates the log). |
//+------------------------------------------------------------------+
#property copyright "mt5sim"
#property version   "1.00"
#property strict

enum ENUM_SMP_MODE { SMP_MODE_A = 0, // Modus A
                     SMP_MODE_B = 1  // Modus B
                   };

input group "Test"
input long          InpMagic     = 777001;                 // Magic
input double        InpLots      = 0.10;                   // Lots
input int           InpSlPoints  = 300;                    // SL distance (points)
input datetime      InpStart     = D'2021.01.05 10:00';    // first trade not before
input ENUM_SMP_MODE InpMode      = SMP_MODE_A;             // Mode
input string        InpTag       = "smp";                  // Tag
input bool          InpUseCommon = true;                   // test FILE_COMMON

struct SmpRec
  {
   long     id;
   int      kind;
   double   vals[4];
   uchar    name[16];
  };

int      g_pass = 0;
int      g_fail = 0;
int      g_phase = 0;          // 0 wait, 1 open, 2 modified, 3 closed/done
ulong    g_ticket = 0;
datetime g_openTime = 0;
long     g_lastMsc = 0;
int      g_timerCalls = 0;
int      g_ticks = 0;
double   g_slSent = 0.0;
string   g_folder = "";

void Check(const bool ok, const string name, const string detail)
  {
   if(ok)
     {
      g_pass++;
      Print("SMP|PASS|", name);
     }
   else
     {
      g_fail++;
      Print("SMP|FAIL|", name, "|", detail);
     }
  }

bool Near(const double a, const double b, const double eps)
  {
   return(MathAbs(a - b) <= eps);
  }

//+------------------------------------------------------------------+
void TestStrings()
  {
   long big = 1234567890123;
   Check(StringFormat("%I64d", big) == "1234567890123", "format_i64", StringFormat("%I64d", big));
   Check(StringFormat("%5.2f|%-4d|%s", 3.14159, 42, "x") == " 3.14|42  |x", "format_mixed",
         StringFormat("%5.2f|%-4d|%s", 3.14159, 42, "x"));
   datetime t = D'2021.01.05 10:30:15';
   Check(TimeToString(t, TIME_DATE | TIME_SECONDS) == "2021.01.05 10:30:15", "time_to_string_sec",
         TimeToString(t, TIME_DATE | TIME_SECONDS));
   Check(TimeToString(t) == "2021.01.05 10:30", "time_to_string_default", TimeToString(t));
   Check(TimeToString(t, TIME_DATE) == "2021.01.05", "time_to_string_date", TimeToString(t, TIME_DATE));
   MqlDateTime dt;
   ZeroMemory(dt);
   TimeToStruct(t, dt);
   Check(dt.year == 2021 && dt.mon == 1 && dt.day == 5 && dt.hour == 10 && dt.min == 30 && dt.sec == 15 &&
         dt.day_of_week == 2 && dt.day_of_year == 4, "time_to_struct", IntegerToString(dt.day_of_week));
   Check(StructToTime(dt) == t, "struct_to_time", "");
   Check(IntegerToString(5, 3, '0') == "005", "integer_to_string_fill", IntegerToString(5, 3, '0'));
   Check(DoubleToString(2.5, 3) == "2.500", "double_to_string", DoubleToString(2.5, 3));
   Check(StringToInteger("42") == 42 && Near(StringToDouble("1.25"), 1.25, 1e-12), "string_to_number", "");
   string s = "a,b,c";
   int n = StringReplace(s, ",", ";");
   Check(n == 2 && s == "a;b;c", "string_replace", s);
   Check(StringFind(s, "b") == 2 && StringSubstr(s, 2, 3) == "b;c" && StringLen(s) == 5, "string_find_substr", "");
   string u = "AbC";
   StringToUpper(u);
   Check(u == "ABC", "string_upper", u);
   StringToLower(u);
   Check(u == "abc", "string_lower", u);
   Check(StringGetCharacter(u, 1) == 'b', "string_get_char", "");
   StringSetCharacter(u, 1, 'x');
   Check(u == "axc", "string_set_char", u);
   Check(ShortToString(65) == "A", "short_to_string", ShortToString(65));
   uchar buf[];
   int cnt = StringToCharArray("hello", buf, 0, -1, CP_UTF8);
   Check(cnt == 6 && ArraySize(buf) == 6 && buf[5] == 0, "string_to_char_array", IntegerToString(cnt));
   Check(CharArrayToString(buf, 0, -1, CP_UTF8) == "hello", "char_array_to_string", CharArrayToString(buf));
  }

void TestMathArrays()
  {
   double z = 0.0;
   double lg = MathLog(z);                 // -inf, no runtime error in MQL5
   Check(!MathIsValidNumber(lg), "math_log0_invalid_no_crash", "");
   Check(Near(MathSqrt(16.0), 4.0, 1e-12) && Near(MathPow(2.0, 10.0), 1024.0, 1e-9), "math_basic", "");
   Check(MathMax(3, 7) == 7 && MathMin(3.5, 1.5) == 1.5 && MathAbs(-2) == 2, "math_minmax", "");
   Check(Near(NormalizeDouble(1.23456, 2), 1.23, 1e-12), "normalize_double", "");
   Check(MathRound(2.5) == 3.0 && MathFloor(-1.5) == -2.0 && MathCeil(1.2) == 2.0, "math_round", "");
   double a[];
   ArrayResize(a, 5);
   ArrayInitialize(a, 1.5);
   double b[];
   int c = ArrayCopy(b, a, 0, 1, 3);
   Check(c == 3 && ArraySize(b) == 3 && b[2] == 1.5, "array_copy", IntegerToString(c));
   ArrayFree(b);
   Check(ArraySize(b) == 0, "array_free", "");
   int fixedArr[4];
   ArrayInitialize(fixedArr, 7);
   Check(ArraySize(fixedArr) == 4 && fixedArr[3] == 7, "fixed_array", "");
  }

void TestStructBytes()
  {
   SmpRec r;
   ZeroMemory(r);
   r.id = 99;
   r.kind = 3;
   r.vals[2] = 2.75;
   StringToCharArray("rec", r.name, 0, -1, CP_ACP);
   uchar raw[];
   bool ok = StructToCharArray(r, raw, 0);
   SmpRec back;
   ZeroMemory(back);
   bool ok2 = CharArrayToStruct(back, raw, 0);
   Check(ok && ok2 && back.id == 99 && back.kind == 3 && back.vals[2] == 2.75 &&
         CharArrayToString(back.name) == "rec", "struct_char_array_roundtrip", IntegerToString(ArraySize(raw)));
  }

void TestFiles()
  {
   g_folder = (MQLInfoInteger(MQL_TESTER) != 0) ? "SMPT" : "SMPL";
   Check(FolderCreate(g_folder, 0), "folder_create", IntegerToString(GetLastError()));
   string tmp = g_folder + "\\rec.tmp";
   string dst = g_folder + "\\rec.bin";
   int i = 0;
   for(i = 0; i < 2; i++)
     {
      SmpRec r;
      ZeroMemory(r);
      r.id = 1000 + i;
      uchar raw[];
      StructToCharArray(r, raw, 0);
      int h = FileOpen(tmp, FILE_WRITE | FILE_BIN);
      Check(h != INVALID_HANDLE, "file_open_write", IntegerToString(GetLastError()));
      if(h == INVALID_HANDLE)
         return;
      uint w = FileWriteArray(h, raw, 0, WHOLE_ARRAY);
      FileFlush(h);
      FileClose(h);
      Check(w == (uint)ArraySize(raw), "file_write_array", IntegerToString((int)w));
      // atomic replace: FILE_REWRITE overwrites an existing destination
      Check(FileMove(tmp, 0, dst, FILE_REWRITE), "file_move_rewrite", IntegerToString(GetLastError()));
      Check(!FileIsExist(tmp, 0) && FileIsExist(dst, 0), "file_move_result", "");
     }
   int h2 = FileOpen(dst, FILE_READ | FILE_BIN);
   uchar back[];
   uint rd = 0;
   if(h2 != INVALID_HANDLE)
     {
      rd = FileReadArray(h2, back, 0, WHOLE_ARRAY);
      Check(FileIsEnding(h2) && FileSize(h2) == rd && FileTell(h2) == rd, "file_size_tell", "");
      FileClose(h2);
     }
   SmpRec rr;
   ZeroMemory(rr);
   CharArrayToStruct(rr, back, 0);
   Check(rr.id == 1001, "file_read_back", IntegerToString(rr.id));
   // without FILE_REWRITE an existing destination is not replaced
   int h3 = FileOpen(tmp, FILE_WRITE | FILE_BIN);
   if(h3 != INVALID_HANDLE)
      FileClose(h3);
   ResetLastError();
   Check(!FileMove(tmp, 0, dst, 0), "file_move_no_rewrite_fails", IntegerToString(GetLastError()));
   FileDelete(tmp, 0);
   // text file, ANSI, CRLF line ends
   string txt = g_folder + "\\t.csv";
   int ht = FileOpen(txt, FILE_WRITE | FILE_TXT | FILE_ANSI);
   if(ht != INVALID_HANDLE)
     {
      FileWriteString(ht, "a,b\n");
      FileClose(ht);
     }
   int ht2 = FileOpen(txt, FILE_READ | FILE_TXT | FILE_ANSI | FILE_SHARE_READ);
   if(ht2 != INVALID_HANDLE)
     {
      Check(FileSize(ht2) == 5, "file_txt_crlf", IntegerToString((int)FileSize(ht2)));
      Check(FileReadString(ht2) == "a,b", "file_read_string", "");
      FileSeek(ht2, 0, SEEK_SET);
      Check(FileTell(ht2) == 0, "file_seek", "");
      FileClose(ht2);
     }
   if(InpUseCommon)
     {
      string cn = "smp_common_" + InpTag + ".txt";
      int hc = FileOpen(cn, FILE_WRITE | FILE_TXT | FILE_ANSI | FILE_COMMON);
      if(hc != INVALID_HANDLE)
        {
         FileWriteString(hc, "common\n");
         FileClose(hc);
        }
      Check(FileIsExist(cn, FILE_COMMON) && !FileIsExist(cn, 0), "file_common", "");
      Check(FileCopy(cn, FILE_COMMON, g_folder + "\\copy.txt", FILE_REWRITE), "file_copy_common_to_local",
            IntegerToString(GetLastError()));
      Check(FileIsExist(g_folder + "\\copy.txt", 0), "file_copy_result", "");
      FileDelete(cn, FILE_COMMON);
     }
   ResetLastError();
   Check(FileOpen("..\\escape.txt", FILE_WRITE | FILE_TXT) == INVALID_HANDLE, "file_sandbox", "");
  }

void TestInfo()
  {
   Check(AccountInfoString(ACCOUNT_CURRENCY) != "" && AccountInfoDouble(ACCOUNT_BALANCE) > 0.0, "account_info", "");
   Check(SymbolInfoInteger(_Symbol, SYMBOL_DIGITS) == _Digits && Near(SymbolInfoDouble(_Symbol, SYMBOL_POINT), _Point, 1e-12),
         "symbol_digits_point", "");
   Check(SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_MIN) > 0.0 && SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_STEP) > 0.0,
         "symbol_volume", "");
   Check(StringLen(SymbolInfoString(_Symbol, SYMBOL_CURRENCY_PROFIT)) == 3, "symbol_currency_profit", "");
   datetime f = 0;
   datetime t = 0;
   bool s = SymbolInfoSessionTrade(_Symbol, MONDAY, 0, f, t);
   Check(s && t > f, "symbol_session", "");
   double p = 0.0;
   bool ok = OrderCalcProfit(ORDER_TYPE_BUY, _Symbol, 1.0, 1800.0, 1801.0, p);
   double cs = SymbolInfoDouble(_Symbol, SYMBOL_TRADE_CONTRACT_SIZE);
   double expect = cs;
   if(AccountInfoString(ACCOUNT_CURRENCY) != SymbolInfoString(_Symbol, SYMBOL_CURRENCY_PROFIT))
      expect = 0.0; // converted: only the sign/magnitude range is checked below
   Check(ok && ((expect > 0.0 && Near(p, expect, 1e-6)) || (expect == 0.0 && p > 0.0)), "order_calc_profit",
         DoubleToString(p, 4));
   double m = 0.0;
   Check(OrderCalcMargin(ORDER_TYPE_BUY, _Symbol, 1.0, 1800.0, m) && m > 0.0, "order_calc_margin", "");
  }

//+------------------------------------------------------------------+
int OnInit()
  {
   Print("SMP|INIT|tester=", MQLInfoInteger(MQL_TESTER), " mode=", (int)InpMode, " tag=", InpTag);
   TestStrings();
   TestMathArrays();
   TestStructBytes();
   TestFiles();
   TestInfo();
   Check(EventSetTimer(60), "event_set_timer", "");
   return(INIT_SUCCEEDED);
  }

void OnDeinit(const int reason)
  {
   EventKillTimer();
   Check(g_timerCalls > 0, "timer_called", IntegerToString(g_timerCalls));
   Check(g_phase == 3, "trade_cycle_complete", IntegerToString(g_phase));
   PrintFormat("SMP|DONE|pass=%d fail=%d reason=%d ticks=%d", g_pass, g_fail, reason, g_ticks);
   Comment("");
  }

void OnTimer()
  {
   g_timerCalls++;
  }

void CheckRates()
  {
   MqlRates r[];
   int n = CopyRates(_Symbol, PERIOD_M5, 0, 3, r);
   Check(n == 3 && r[0].time < r[1].time && r[1].time < r[2].time, "copy_rates_pos_order", IntegerToString(n));
   if(n != 3)
      return;
   datetime curOpen = r[2].time;   // start_pos 0 = current (forming) bar
   MqlRates q[];
   int m = CopyRates(_Symbol, PERIOD_M5, (datetime)(curOpen - 1), 2, q);
   Check(m == 2 && q[1].time == curOpen - 300 && q[0].time == curOpen - 600, "copy_rates_time_le_start",
         IntegerToString(m));
   MqlRates e[];
   int k = CopyRates(_Symbol, PERIOD_M5, curOpen, 1, e);
   Check(k == 1 && e[0].time == curOpen, "copy_rates_time_exact", "");
   MqlTick tk[];
   MqlTick last;
   ZeroMemory(last);
   SymbolInfoTick(_Symbol, last);
   int c = CopyTicksRange(_Symbol, tk, COPY_TICKS_INFO, (ulong)(last.time_msc - 600000), (ulong)last.time_msc);
   Check(c > 0 && tk[c - 1].time_msc == last.time_msc && tk[0].time_msc >= last.time_msc - 600000,
         "copy_ticks_range", IntegerToString(c));
  }

bool OpenBuy(const MqlTick &t)
  {
   MqlTradeRequest req;
   MqlTradeResult res;
   ZeroMemory(req);
   ZeroMemory(res);
   req.action = TRADE_ACTION_DEAL;
   req.symbol = _Symbol;
   req.volume = InpLots;
   req.type = ORDER_TYPE_BUY;
   req.price = t.ask;
   req.sl = NormalizeDouble(t.bid - InpSlPoints * _Point, _Digits);
   req.tp = 0.0;
   req.deviation = 50;
   req.magic = (ulong)InpMagic;
   req.comment = "smp open";
   req.type_filling = ORDER_FILLING_FOK;
   bool ok = OrderSend(req, res);
   Check(ok && res.retcode == TRADE_RETCODE_DONE && res.deal > 0 && res.order > 0, "order_send_open",
         IntegerToString((int)res.retcode));
   if(!ok)
      return(false);
   g_ticket = res.order;
   g_slSent = req.sl;
   Check(PositionSelectByTicket(g_ticket), "position_select", "");
   Check(PositionGetInteger(POSITION_IDENTIFIER) == (long)res.order && PositionGetInteger(POSITION_TICKET) == (long)res.order,
         "position_identifier_is_order", "");
   Check(Near(PositionGetDouble(POSITION_SL), req.sl, 1e-9) && PositionGetInteger(POSITION_MAGIC) == InpMagic,
         "position_sl_magic", "");
   Check(HistorySelectByPosition((long)g_ticket) && HistoryDealsTotal() == 1 && HistoryOrdersTotal() == 1,
         "history_by_position", IntegerToString(HistoryDealsTotal()));
   ulong d = HistoryDealGetTicket(0);
   double comm = HistoryDealGetDouble(d, DEAL_COMMISSION);
   Check(comm < 0.0 && HistoryDealGetInteger(d, DEAL_ENTRY) == DEAL_ENTRY_IN, "deal_commission_in", DoubleToString(comm, 2));
   Check(Near(HistoryOrderGetDouble(g_ticket, ORDER_SL), req.sl, 1e-9), "history_order_sl", "");
   return(true);
  }

void OnTick()
  {
   MqlTick t;
   ZeroMemory(t);
   if(!SymbolInfoTick(_Symbol, t))
      return;
   g_ticks++;
   if(g_lastMsc > 0 && t.time_msc < g_lastMsc)
      Check(false, "tick_time_monotonic", "");
   g_lastMsc = t.time_msc;
   if(g_phase == 0 && t.time >= InpStart)
     {
      CheckRates();
      if(OpenBuy(t))
        {
         g_phase = 1;
         g_openTime = t.time;
        }
      else
         g_phase = 3;
      return;
     }
   if(g_phase == 1 && (t.time - g_openTime >= 600 || !PositionSelectByTicket(g_ticket)))
     {
      if(!PositionSelectByTicket(g_ticket))
        {
         Print("SMP|INFO|position closed by the broker before the modify test");
         g_phase = 3;
         return;
        }
      MqlTradeRequest req;
      MqlTradeResult res;
      ZeroMemory(req);
      ZeroMemory(res);
      req.action = TRADE_ACTION_SLTP;
      req.symbol = _Symbol;
      req.position = g_ticket;
      req.sl = NormalizeDouble(t.bid - 2 * InpSlPoints * _Point, _Digits);
      req.tp = 0.0;
      req.magic = (ulong)InpMagic;
      bool ok = OrderSend(req, res);
      Check(ok && res.retcode == TRADE_RETCODE_DONE, "sltp_modify", IntegerToString((int)res.retcode));
      MqlTradeResult res2;
      ZeroMemory(res2);
      bool ok2 = OrderSend(req, res2);
      Check(!ok2 && res2.retcode == TRADE_RETCODE_NO_CHANGES, "sltp_no_changes", IntegerToString((int)res2.retcode));
      req.sl = NormalizeDouble(t.bid + 10 * _Point, _Digits);   // above bid: invalid for a long
      MqlTradeResult res3;
      ZeroMemory(res3);
      bool ok3 = OrderSend(req, res3);
      Check(!ok3 && res3.retcode == TRADE_RETCODE_INVALID_STOPS, "sltp_invalid_stops", IntegerToString((int)res3.retcode));
      g_phase = 2;
      return;
     }
   if(g_phase == 2 && (t.time - g_openTime >= 1800 || !PositionSelectByTicket(g_ticket)))
     {
      if(PositionSelectByTicket(g_ticket))
        {
         MqlTradeRequest req;
         MqlTradeResult res;
         ZeroMemory(req);
         ZeroMemory(res);
         req.action = TRADE_ACTION_DEAL;
         req.symbol = _Symbol;
         req.position = g_ticket;
         req.volume = PositionGetDouble(POSITION_VOLUME);
         req.type = ORDER_TYPE_SELL;
         req.price = t.bid;
         req.deviation = 50;
         req.magic = (ulong)InpMagic;
         req.comment = "smp close";
         req.type_filling = ORDER_FILLING_IOC;
         bool ok = OrderSend(req, res);
         Check(ok && res.retcode == TRADE_RETCODE_DONE, "order_send_close", IntegerToString((int)res.retcode));
        }
      Check(PositionsTotal() == 0, "positions_after_close", IntegerToString(PositionsTotal()));
      Check(HistorySelect(0, TimeCurrent() + 1), "history_select", "");
      int outs = 0;
      for(int i = 0; i < HistoryDealsTotal(); i++)
        {
         ulong d = HistoryDealGetTicket(i);
         if(HistoryDealGetInteger(d, DEAL_POSITION_ID) == (long)g_ticket && HistoryDealGetInteger(d, DEAL_ENTRY) == DEAL_ENTRY_OUT)
            outs++;
        }
      Check(outs == 1, "history_out_deal", IntegerToString(outs));
      Comment("sample ea: trade cycle done");
      g_phase = 3;
     }
  }

double OnTester()
  {
   return(TesterStatistics(STAT_TRADES));
  }
//+------------------------------------------------------------------+
