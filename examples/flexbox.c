// Флексбокс
#include <react98.h>

static const char *along[] = { "start", "center", "end", "between", "around", "evenly" };
static const char *across[] = { "start", "center", "end", "stretch" };
static const char *words[] = { "Раз", "Два", "Много слов", "Три", "Ёлка", "Окно", "Мышь", "Дискета", "Модем" };

void App(void)
{
	int *justify = useState(int, 3), *align = useState(int, 1), *count = useState(int, 5);
	int *wrap = useState(int, 1), *grow = useState(int, 0), i;
	return (
		<Column gap={8}>
			<Row>
				<Text>justify</Text>
				<Select items={along} bind={*justify} width={90} />
				<Text>align</Text>
				<Select items={across} bind={*align} width={90} />
				<Checkbox bind={*wrap}>wrap</Checkbox>
				<Checkbox bind={*grow}>grow</Checkbox>
			</Row>
			<Row>
				<Text>Кнопок: {*count}</Text>
				<Slider bind={*count} min={1} max={9} grow />
			</Row>
			<Group title="Тяните окно за угол" grow>
				<Row grow gap={8} wrap={*wrap} justify={along[*justify]} align={across[*align]}>
					{for (i = 0; i < *count; i++)
						<Button key={i} size={i % 3 == 1 ? 20 : 11} grow={*grow}>{words[i]}</Button>
					}
				</Row>
			</Group>
		</Column>
	);
}

RUN("Флексбокс", 470, 300)
