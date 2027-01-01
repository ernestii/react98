// Калькулятор
#include <react98.h>

static char shown[32] = "0";
static double saved;
static char sign;           /* что сделать, когда придёт второе число */
static int fresh = 1;       /* следующая цифра начинает новое число */

void show(double v) { sprintf(shown, "%.12g", v); fresh = 1; }

void count(void)
{
	double v = atof(shown);
	if (sign == '/' && v == 0) { strcpy(shown, "На ноль нельзя"); sign = 0; fresh = 1; return; }
	if (sign == '+') v = saved + v;
	if (sign == '-') v = saved - v;
	if (sign == '*') v = saved * v;
	if (sign == '/') v = saved / v;
	sign = 0;
	show(v);
}

void press(char c)
{
	int n = strlen(shown);
	if (c == 'C') { show(0); sign = 0; }
	else if (c == '%') show(atof(shown) / 100);
	else if (c == '<') { if (fresh || n < 2) show(0); else shown[n - 1] = 0; }
	else if (c == '=') count();
	else if (strchr("+-*/", c)) { if (sign && !fresh) count(); saved = atof(shown); sign = c; fresh = 1; }
	else {
		if (fresh) { strcpy(shown, c == '.' ? "0" : ""); n = strlen(shown); fresh = 0; }
		if (n > 14 || (c == '.' && strchr(shown, '.'))) return;
		if (!strcmp(shown, "0") && c != '.') n = 0;
		shown[n] = c; shown[n + 1] = 0;
	}
}

void Key(char c)
{
	return <Button width={c == '=' ? 98 : 46} height={34} size={16} bold={!isdigit(c)} onClick={() => press(c)}>{c}</Button>;
}

void App(void)
{
	static char *rows[] = { "C<%/", "789*", "456-", "123+", "0.=" };
	int r, i;
	return (
		<Column>
			<Row height={34}><Space /><Text size={24}>{shown}</Text></Row>
			<Line />
			{for (r = 0; r < 5; r++)
				<Row key={r}>
					{for (i = 0; rows[r][i]; i++) <Key key={i} c={rows[r][i]} />}
				</Row>
			}
		</Column>
	);
}

RUN("Калькулятор", 0, 0)
