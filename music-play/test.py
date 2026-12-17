from pathlib import Path
import subprocess
exe = Path(__file__).with_name("music_player.exe").resolve()

def run(data):
    return subprocess.run([exe], input=data, capture_output=True,
                          encoding="utf8", timeout=5, check=True).stdout

empty = run("x\n3\n4\n5\n2\n4\n0\n0\n")
for msg in ["无效的选择","播放历史为空","播放队列为空","歌曲列表为空","至少需要两首歌"]:
    assert msg in empty
songs = "1\n1\nB\n歌手乙\n专辑乙\n1\nA\n歌手甲\n专辑甲\n"
out = run(songs+"3\nA\n\n新歌手\n\n4\nA\n6\n0\n2\n1\nA\n1\nB\n2\n0\n1\n2\nA\n0\n4\n4\n4\n3\n3\n5\n0\n")
a,b = "A | 新歌手 | 专辑甲","B | 歌手乙 | 专辑乙"
assert f"1. {a}\n2. {b}" in out
assert [s.splitlines()[0] for s in out.split("正在播放：")[1:]] == [a,b,b]
assert out.count(f"最近播放在前\n{b}\n{a}") == 2
assert "播放队列为空" in out
out = run(songs+"0\n2\n1\nA\n1\nB\n4\n2\n3\n2\n1\nB\n0\n4\n0\n")
assert sorted(out.split("队首在前\n")[1].splitlines()[:2]) == ["A | 歌手甲 | 专辑甲",b]
assert "播放队列为空" in out and "正在播放："+b in out
assert "输入过长" in run("1\n1\n"+"长"*100+"\n")
assert "感谢使用" in run(songs+"2\nB\n2\nA\n5\n")
print("PASS")
