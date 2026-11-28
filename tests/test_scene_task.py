"""Exercise the main scene loop task extracted from task_constructors.c."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'src/task_constructors.c'


def extract(start, end):
    text = SOURCE.read_text()
    i = text.index(start)
    return text[i:text.index(end, i) + len(end)]


def extract_function(name):
    text = SOURCE.read_text()
    match = re.search(r'^AT\("[0-9A-F]+"\)\n?[^\n]*\b' + name + r'\(', text, re.M)
    end = text.index('\n}\n', match.start()) + 3
    return text[match.start():end]


PROGRAM = r'''
#include <assert.h>
#include <string.h>

struct EngineTask;
static int selections, modesStarted, field12EE = 0, flagCalls;
static u32 counter4240;
static s16 startedMode;
static u32 *lastResult;

void GameStateSetField12EE(s32 value) { field12EE = value; }
void IwramSetFlags0810(s32 mode, s32 enabled) { assert(mode == flagCalls && !enabled); flagCalls++; }
struct EngineTask *CreateTask6C8F0(u32 *completion) { selections++; *completion = 0; lastResult = completion; return 0; }
u8 *CreateSceneModeTask(s16 mode, s32 *result) { modesStarted++; startedMode = mode; *result = 0; return 0; }
u32 GameStateGetField4240(void) { return counter4240; }
void GameStateSetField4240(u32 value) { counter4240 = value; }

int main(void)
{
    struct SceneTask task;
    memset(&task, 0, sizeof(task));
    assert(sizeof(struct SceneTaskData) == 88);

    SceneTask(&task);
    assert(field12EE == -1 && flagCalls == 4 && task.stage == SCENE_STAGE_SELECT);
    SceneTask(&task);
    assert(selections == 1 && lastResult == &task.data.result);
    assert(task.stage == SCENE_STAGE_WAIT_SELECT);
    SceneTask(&task);
    assert(task.stage == SCENE_STAGE_WAIT_SELECT);
    task.data.result = 3;
    SceneTask(&task);
    assert(task.data.mode == 3 && task.stage == SCENE_STAGE_RUN_MODE);
    SceneTask(&task);
    assert(modesStarted == 1 && startedMode == 3 && task.stage == SCENE_STAGE_WAIT_MODE);
    SceneTask(&task);
    assert(task.stage == SCENE_STAGE_WAIT_MODE);
    task.data.result = (u32)-1;
    SceneTask(&task);
    assert(task.stage == SCENE_STAGE_SELECT && counter4240 == 7);
    return 0;
}
'''


class SceneTaskTests(unittest.TestCase):
    def test_scene_loop(self):
        body = '\n'.join([
            '#include "gba/types.h"',
            '#define AT(x)',
            extract('struct SceneTaskData\n{', '};\n'),
            extract('struct SceneTask\n{', '};\n'),
            extract('enum\n{\n    SCENE_STAGE_INIT', '};\n'),
            'u8 *CreateSceneModeTask(s16 mode, s32 *result);',
            'struct EngineTask *CreateTask6C8F0(u32 *completion);',
            'void GameStateSetField12EE(s32 value);',
            'void IwramSetFlags0810(s32 mode, s32 enabled);',
            'u32 GameStateGetField4240(void);',
            'void GameStateSetField4240(u32 value);',
            extract_function('SceneTask'),
        ])
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            (folder / 'test.c').write_text(body + PROGRAM)
            exe = folder / 'test'
            subprocess.run(['gcc', '-O2', '-I' + str(ROOT / 'include'),
                            str(folder / 'test.c'), '-o', str(exe)], check=True)
            result = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == '__main__':
    unittest.main()
