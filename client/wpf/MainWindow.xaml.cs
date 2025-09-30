using System;
using System.Text;
using System.Text.Json;
using System.Windows;
using System.Windows.Threading;
using System.Net.Sockets;

namespace TriviadorWpf
{
    public partial class MainWindow : Window
    {
        TcpClient? _client;
        NetworkStream? _stream;
        DispatcherTimer _timer = new DispatcherTimer();
        DateTime _questionStart;
        int _currentQuestionId = -1;
        double _timeLimit = 15;

        public MainWindow()
        {
            InitializeComponent();
            _timer.Interval = TimeSpan.FromMilliseconds(50);
            _timer.Tick += (_, __) => UpdateTimer();
        }

        private void Log(string s){ LogBox.AppendText(s + Environment.NewLine); LogBox.ScrollToEnd(); }

        private void Connect_Click(object sender, RoutedEventArgs e)
        {
            try{
                _client = new TcpClient();
                _client.Connect("127.0.0.1", 5555);
                _stream = _client.GetStream();
                Send(1, NameBox.Text); // Hello
                StatusText.Text = "Connected.";
                BeginRead();
            }catch(Exception ex){ MessageBox.Show(ex.Message); }
        }

        private void Join_Click(object sender, RoutedEventArgs e)
        {
            Send(2, "0"); // JoinLobby auto
        }

        private void Answer_Click(object sender, RoutedEventArgs e)
        {
            if (_currentQuestionId < 0 || _stream == null) return;
            var btn = (System.Windows.Controls.Button)sender;
            int idx = int.Parse(btn.Tag.ToString()!);
            var elapsed = (DateTime.UtcNow - _questionStart).TotalSeconds;
            var payload = $"{_currentQuestionId}|{idx}|{elapsed:0.00}";
            Send(7, payload); // Answer
        }

        void UpdateTimer()
        {
            var elapsed = (DateTime.UtcNow - _questionStart).TotalSeconds;
            var progress = Math.Min(1.0, elapsed / _timeLimit);
            TimerBar.Value = progress;
        }

        void BeginRead()
        {
            if (_stream == null) return;
            byte[] lenbuf = new byte[4];
            _stream.BeginRead(lenbuf, 0, 4, ar => {
                try{
                    int read = _stream!.EndRead(ar);
                    if (read != 4) return;
                    int len = BitConverter.ToInt32(lenbuf, 0);
                    byte[] body = new byte[len];
                    int got = 0;
                    while (got < len) got += _stream.Read(body, got, len-got);
                    byte type = body[0];
                    string payload = Encoding.UTF8.GetString(body, 1, len-1);
                    Dispatcher.Invoke(() => HandleMessage(type, payload));
                    BeginRead();
                }catch{ }
            }, null);
        }

        void HandleMessage(byte type, string payload)
        {
            Log($"[server {type}] {payload}");
            try{
                using var doc = JsonDocument.Parse(payload);
                var root = doc.RootElement;
                string innerType = root.GetProperty("type").GetString() ?? "";
                if (innerType == "question")
                {
                    var data = root.GetProperty("data");
                    _currentQuestionId = data.GetProperty("id").GetInt32();
                    _timeLimit = data.GetProperty("timeLimit").GetDouble();
                    QuestionText.Text = data.GetProperty("text").GetString();
                    var opts = data.GetProperty("options").EnumerateArray();
                    var list = new System.Collections.Generic.List<string>();
                    foreach (var x in opts) list.Add(x.GetString());
                    Opt0.Content = list[0]; Opt1.Content = list[1]; Opt2.Content = list[2]; Opt3.Content = list[3];
                    _questionStart = DateTime.UtcNow; _timer.Start();
                }
                else if (innerType == "scoreboard")
                {
                    _timer.Stop(); TimerBar.Value = 0;
                    var items = root.GetProperty("items").EnumerateArray();
                    var sb = new StringBuilder();
                    foreach (var x in items)
                    {
                        var name = x.GetProperty("name").GetString();
                        var pts = x.GetProperty("points").GetInt32();
                        sb.AppendLine($"{name,-16} {pts,4} pts");
                    }
                    ScoreText.Text = sb.ToString();
                }
            }catch{}
        }

        void Send(byte type, string text)
        {
            if (_stream == null) return;
            var payload = Encoding.UTF8.GetBytes(text);
            var buf = new byte[4 + 1 + payload.Length];
            var len = 1 + payload.Length;
            Array.Copy(BitConverter.GetBytes(len), 0, buf, 0, 4);
            buf[4] = type;
            Array.Copy(payload, 0, buf, 5, payload.Length);
            _stream.Write(buf, 0, buf.Length);
        }
    }
}
