// Список дел
#include <react98.h>

#define MAX 200
typedef struct { int id, done; char text[80]; } Task;

static Task tasks[MAX];
static int count, last_id;

void add(char *text)
{
	if (!*text || count == MAX) return;
	tasks[count].id = ++last_id;
	tasks[count].done = 0;
	lstrcpyn(tasks[count++].text, text, 80);
	*text = 0;
}

void drop(int id)
{
	int i;
	for (i = 0; i < count; i++) if (tasks[i].id == id) { memmove(&tasks[i], &tasks[i + 1], (count - i - 1) * sizeof(Task)); count--; return; }
}

/* Одна строчка списка. Сама помнит, сколько секунд она на экране */
void TaskRow(Task *t)
{
	int *age = useState(int, 0);
	if (useInterval(1000)) (*age)++;
	return (
		<Row>
			<Checkbox bind={t->done}>{t->text}</Checkbox>
			<Space />
			<Text color={RGB(128, 128, 128)}>{*age} с</Text>
			<Button onClick={() => drop(t->id)}>Убрать</Button>
		</Row>
	);
}

void App(void)
{
	static char text[80];
	int *show = useState(int, 0);
	int i, done = 0;
	if (useEffect(1)) { add(strcpy(text, "Встретить новый год")); add(strcpy(text, "Написать React для Windows 98")); add(strcpy(text, "Оливье")); }
	for (i = 0; i < count; i++) done += tasks[i].done;

	return (
		<Column>
			<Row>
				<Input bind={text} grow onEnter={() => add(text)} />
				<Button disabled={!*text} onClick={() => add(text)}>Добавить</Button>
			</Row>
			<Row>
				<Radio bind={*show} value={0}>Все</Radio>
				<Radio bind={*show} value={1}>Остались</Radio>
				<Radio bind={*show} value={2}>Готовы</Radio>
			</Row>
			<Group title="Дела" grow>
				{for (i = 0; i < count; i++) {
					if (*show == 1 && tasks[i].done) continue;
					if (*show == 2 && !tasks[i].done) continue;
					<TaskRow key={tasks[i].id} t={&tasks[i]} />
				}}
				{count == 0 && <Text>Пусто. Можно отдыхать.</Text>}
			</Group>
			<Progress value={done} max={count ? count : 1} />
			<Text>Готово {done} из {count}</Text>
		</Column>
	);
}

RUN("Список дел", 420, 340)
