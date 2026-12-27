//---
//	parser: Reads LaTeX math and builds the formula tree
//
//	A recursive descent parser that never fails: mistakes are counted and
//	whatever could be understood is kept. Unknown commands are written out
//	in the formula so that they can be spotted.
//---

#include <TeX/TeX.h>
#include <TeX/config.h>
#include <TeX/node.h>
#include <TeX/flow.h>
#include <TeX/env.h>

#include <string.h>

struct parser
{
	/* Next character to read */
	char const *s;
	/* Current nesting */
	int depth;
	/* The next sign has something on its left ("a-b" and not "-b") */
	int binary;
};

static int errors = 0;

int TeX_errors(void)
{
	return errors;
}

//---
//	Command tables
//---

/* Symbols found in the font. A nonzero [pad] adds space around operators */
static struct { char const *name; char const *utf8; int pad; } const symbols[] = {
	{ "alpha", "α", 0 }, { "beta", "β", 0 }, { "gamma", "γ", 0 }, { "delta", "δ", 0 },
	{ "epsilon", "ε", 0 }, { "varepsilon", "ε", 0 }, { "zeta", "ζ", 0 },
	{ "eta", "η", 0 }, { "theta", "θ", 0 }, { "iota", "ι", 0 }, { "kappa", "κ", 0 },
	{ "lambda", "λ", 0 }, { "mu", "μ", 0 }, { "nu", "ν", 0 }, { "xi", "ξ", 0 },
	{ "pi", "π", 0 }, { "rho", "ρ", 0 }, { "sigma", "σ", 0 }, { "tau", "τ", 0 },
	{ "upsilon", "υ", 0 }, { "phi", "φ", 0 }, { "varphi", "φ", 0 }, { "chi", "χ", 0 },
	{ "psi", "ψ", 0 }, { "omega", "ω", 0 },
	{ "Gamma", "Γ", 0 }, { "Delta", "Δ", 0 }, { "Theta", "Θ", 0 },
	{ "Lambda", "Λ", 0 }, { "Xi", "Ξ", 0 }, { "Pi", "Π", 0 }, { "Sigma", "Σ", 0 },
	{ "Phi", "Φ", 0 }, { "Psi", "Ψ", 0 }, { "Omega", "Ω", 0 },

	{ "infty", "∞", 0 }, { "partial", "∂", 0 }, { "nabla", "∇", 0 },
	{ "hbar", "ℏ", 0 }, { "angle", "∠", 0 }, { "degree", "°", 0 },
	{ "forall", "∀", 0 }, { "exists", "∃", 0 }, { "emptyset", "∅", 0 },
	{ "prime", "′", 0 }, { "ldots", "...", 0 }, { "dots", "...", 0 },
	{ "cdots", "···", 0 },

	{ "cdot", "·", 1 }, { "times", "×", 1 }, { "div", "÷", 1 },
	{ "pm", "±", 2 }, { "mp", "∓", 2 },
	{ "le", "≤", 2 }, { "leq", "≤", 2 }, { "ge", "≥", 2 },
	{ "geq", "≥", 2 }, { "ne", "≠", 2 }, { "neq", "≠", 2 },
	{ "approx", "≈", 2 }, { "propto", "∝", 2 }, { "in", "∈", 2 },
	{ "to", "→", 2 }, { "rightarrow", "→", 2 }, { "leftarrow", "←", 2 },
	{ "leftrightarrow", "↔", 2 }, { "Rightarrow", "⇒", 2 },
	{ "subset", "⊂", 2 }, { "cup", "∪", 2 }, { "cap", "∩", 2 },
	{ "parallel", "||", 2 }, { "mid", "|", 2 },
	{ NULL, NULL, 0 },
};

/* Function names, written as they are */
static char const *const functions[] = {
	"sin", "cos", "tan", "cot", "sec", "csc", "arcsin", "arccos", "arctan",
	"sinh", "cosh", "tanh", "ln", "log", "exp", "arg", "det", "dim", "ker",
	"deg", NULL,
};
/* Functions with bounds below them */
static char const *const operators[] = {
	"lim", "max", "min", "sup", "inf", NULL,
};

static struct { char const *name; char type; } const accents[] = {
	{ "hat", '^' }, { "widehat", '^' }, { "tilde", '~' },
	{ "widetilde", '~' }, { "dot", '.' }, { "ddot", ':' }, { "bar", '-' },
	{ "overline", '-' }, { "underline", '_' }, { NULL, 0 },
};

/* Environments: alignment and delimiters */
static struct { char const *name; char align, left, right; } const envs[] = {
	{ "matrix", 'c', 0, 0 }, { "pmatrix", 'c', '(', ')' },
	{ "bmatrix", 'c', '[', ']' }, { "Bmatrix", 'c', '{', '}' },
	{ "vmatrix", 'c', '|', '|' }, { "cases", 'l', '{', '.' },
	{ "aligned", 'a', 0, 0 }, { "align", 'a', 0, 0 }, { NULL, 0, 0, 0 },
};

static int find(char const *const *list, char const *name)
{
	for(int i = 0; list[i]; i++) if(!strcmp(list[i], name)) return 1;
	return 0;
}

//---
//	Reading characters
//---

static int is_letter(int c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static void skip_spaces(struct parser *p)
{
	while(*p->s == ' ' || *p->s == '\n' || *p->s == '\t' || *p->s == '\r')
		p->s++;
}

/* Length of the UTF-8 character at [s], which is not at the end */
static int utf8_length(char const *s)
{
	int n = 1;
	if((*s & 0xc0) == 0xc0) while((s[n] & 0xc0) == 0x80 && n < 4) n++;
	return n;
}

/* Read a command name after the backslash */
static void read_name(struct parser *p, char *name)
{
	int n = 0;
	while(is_letter(*p->s))
	{
		if(n < TEX_PARSER_BUFSIZE - 1) name[n++] = *p->s;
		p->s++;
	}
	name[n] = 0;
}

/* Read "{name}" */
static void read_braces(struct parser *p, char *text)
{
	int n = 0;
	text[0] = 0;
	skip_spaces(p);
	if(*p->s != '{') { errors++; return; }
	p->s++;

	while(*p->s && *p->s != '}')
	{
		int length = utf8_length(p->s);
		if(n + length < TEX_PARSER_BUFSIZE)
		{
			memcpy(text + n, p->s, length);
			n += length;
		}
		p->s += length;
	}
	text[n] = 0;
	if(*p->s) p->s++;
	else errors++;
}

//---
//	Making nodes
//---

/* Where the parsed nodes go: either a flow, or an environment */
struct target
{
	struct TeX_Flow *flow;
	struct TeX_Env *env;
};

static void add(struct target *t, struct TeX_Node *node)
{
	if(!node) return;
	if(t->env) t->env->add_node(t->env, node);
	else t->flow = TeX_flow_add_node(t->flow, node);
}

static struct TeX_Node *text(char const *str, int pad)
{
	struct TeX_Node *node = TeX_node_text(str);
	if(node) node->pad = pad;
	return node;
}

static struct TeX_Node *command(char const *name, int subtype)
{
	struct TeX_Node *node = TeX_node_command(name);
	if(node) node->subtype = subtype;
	return node;
}

static struct TeX_Flow *wrap(struct TeX_Node *node)
{
	return TeX_flow_add_node(NULL, node);
}

//---
//	The parser itself
//---

static void parse_item(struct parser *p, struct target *t);

/* What stops a sequence of items */
static int at_end(struct parser *p, int stop)
{
	skip_spaces(p);
	if(!*p->s) return 1;
	if(stop == '\\') return !strncmp(p->s, "\\end", 4) && !is_letter(p->s[4]);
	return *p->s == stop;
}

static struct TeX_Flow *parse_until(struct parser *p, int stop)
{
	struct target t = { TeX_flow_empty(), NULL };
	int binary = p->binary;

	p->binary = 0;
	while(!at_end(p, stop)) parse_item(p, &t);
	p->binary = binary;

	if(*p->s) p->s++;
	else errors++;
	return t.flow;
}

/* An argument is either in braces or a single item: \frac12, x^\alpha */
static struct TeX_Flow *parse_arg(struct parser *p)
{
	skip_spaces(p);
	if(*p->s == '{')
	{
		p->s++;
		return parse_until(p, '}');
	}

	struct target t = { TeX_flow_empty(), NULL };
	int c = *p->s;

	if(!c || c == '}' || c == '&' || c == '^' || c == '_') errors++;
	else if(c == '\\')
	{
		int binary = p->binary;
		p->binary = 0;
		parse_item(p, &t);
		p->binary = binary;
	}
	else
	{
		char str[5] = { 0 };
		int length = utf8_length(p->s);
		memcpy(str, p->s, length);
		p->s += length;
		add(&t, text(c == '-' ? "−" : c == '\'' ? "′" : str, 0));
	}
	return t.flow;
}

/* Delimiter after \left and \right */
static int parse_delimiter(struct parser *p)
{
	static struct { char const *name; char c; } const names[] = {
		{ "langle", '<' }, { "rangle", '>' }, { "lbrace", '{' },
		{ "rbrace", '}' }, { "lvert", '|' }, { "rvert", '|' },
		{ "vert", '|' }, { NULL, 0 },
	};

	skip_spaces(p);
	int c = *p->s;
	if(c == '\\')
	{
		p->s++;
		if(is_letter(*p->s))
		{
			char name[TEX_PARSER_BUFSIZE];
			read_name(p, name);
			for(int i = 0; names[i].name; i++)
				if(!strcmp(names[i].name, name))
					return names[i].c;
			errors++;
			return '.';
		}
		c = *p->s;
	}
	if(!c || !strchr("()[]{}<>|.", c)) { errors++; return '.'; }
	p->s++;
	return c;
}

static void parse_environment(struct parser *p, struct target *t)
{
	char name[TEX_PARSER_BUFSIZE], end[TEX_PARSER_BUFSIZE];
	int i = 0, binary = p->binary;

	read_braces(p, name);
	while(envs[i].name && strcmp(envs[i].name, name)) i++;
	if(!envs[i].name) { errors++; i = 0; }

	struct target m = { NULL, TeX_env_matrix() };
	if(!m.env) { p->s += strlen(p->s); return; }
	TeX_env_matrix_align(m.env, envs[i].align);

	p->binary = 0;
	while(!at_end(p, '\\'))
	{
		if(*p->s == '&')
		{
			p->s++;
			m.env->add_separator(m.env);
			/* The right side of "a &= b" */
			p->binary = envs[i].align == 'a';
		}
		else if(p->s[0] == '\\' && p->s[1] == '\\')
		{
			p->s += 2;
			m.env->add_break(m.env);
			p->binary = 0;
		}
		else parse_item(p, &m);
	}
	p->binary = binary;
	TeX_env_matrix_trim(m.env);

	if(*p->s)
	{
		p->s += 4;
		read_braces(p, end);
		if(strcmp(name, end)) errors++;
	}
	else errors++;

	struct TeX_Node *node = TeX_node_env(m.env);
	if(!node) { m.env->free(m.env); return; }
	if(envs[i].left) add(t, command("left", envs[i].left));
	add(t, node);
	if(envs[i].right) add(t, command("right", envs[i].right));
}

static void parse_command(struct parser *p, struct target *t)
{
	char name[TEX_PARSER_BUFSIZE + 1];
	struct TeX_Node *node;
	int binary = p->binary;
	p->binary = 1;

	/* Commands made of a single symbol */
	if(!is_letter(*p->s))
	{
		int c = *p->s;
		if(!c) { errors++; return; }
		p->s++;

		if(c == ',' || c == ':' || c == ';' || c == ' ')
		{
			add(t, command("\\space", c == ',' ? 1 : c == ' ' ? 5 : 3));
			p->binary = binary;
		}
		else if(c == '!' || c == '\\') p->binary = binary;
		else if(strchr("{}%$#_&|", c))
		{
			char str[3] = { c, c == '|' ? c : 0, 0 };
			add(t, text(str, 0));
			if(c == '{') p->binary = 0;
		}
		else errors++;
		return;
	}

	read_name(p, name);

	for(int i = 0; symbols[i].name; i++)
	{
		if(strcmp(symbols[i].name, name)) continue;
		int pad = symbols[i].pad;
		int sign = !strcmp(name, "pm") || !strcmp(name, "mp");
		add(t, text(symbols[i].utf8, sign && !binary ? 0 : pad));
		p->binary = !pad;
		return;
	}
	for(int i = 0; accents[i].name; i++)
	{
		if(strcmp(accents[i].name, name)) continue;
		add(t, TeX_node_add_arg(command("\\acc", accents[i].type),
			parse_arg(p)));
		return;
	}

	int limits = find(operators, name);
	if(limits || find(functions, name) || !strcmp(name, "operatorname"))
	{
		if(!strcmp(name, "operatorname")) read_braces(p, name);
		node = text(name, 0);
		if(limits) node = TeX_node_add_arg(command("\\op", 0), wrap(node));
		add(t, node);

		/* "sin x" but "sin(x)" and "sin^2 x" */
		skip_spaces(p);
		if(*p->s && !strchr("(^_[}&", *p->s) &&
			strncmp(p->s, "\\left", 5))
			add(t, command("\\space", 2));
		p->binary = 0;
	}
	else if(!strcmp(name, "frac") || !strcmp(name, "dfrac") ||
		!strcmp(name, "tfrac"))
	{
		node = TeX_node_add_arg(command("frac", 0), parse_arg(p));
		add(t, TeX_node_add_arg(node, parse_arg(p)));
	}
	else if(!strcmp(name, "binom"))
	{
		node = TeX_node_add_arg(command("frac", 1), parse_arg(p));
		node = TeX_node_add_arg(node, parse_arg(p));
		add(t, command("left", '('));
		add(t, node);
		add(t, command("right", ')'));
	}
	else if(!strcmp(name, "sqrt"))
	{
		struct TeX_Flow *index = NULL;
		skip_spaces(p);
		if(*p->s == '[')
		{
			p->s++;
			index = parse_until(p, ']');
		}
		node = TeX_node_add_arg(command("sqrt", 0), parse_arg(p));
		add(t, TeX_node_add_arg(node, index));
	}
	else if(!strcmp(name, "vec") || !strcmp(name, "overrightarrow"))
		add(t, TeX_node_add_arg(command("vec", 0), parse_arg(p)));
	else if(!strcmp(name, "left"))
	{
		add(t, command("left", parse_delimiter(p)));
		p->binary = 0;
	}
	else if(!strcmp(name, "right"))
		add(t, command("right", parse_delimiter(p)));
	else if(!strcmp(name, "langle") || !strcmp(name, "rangle"))
		add(t, text(name[0] == 'l' ? "<" : ">", 0));
	else if(!strcmp(name, "sum") || !strcmp(name, "prod"))
	{
		add(t, command(name, 0));
		p->binary = 0;
	}
	else if(!strcmp(name, "int") || !strcmp(name, "iint") ||
		!strcmp(name, "iiint") || !strcmp(name, "oint"))
	{
		int n = strlen(name) - 2;
		if(name[0] == 'o') add(t, command("int", 'o'));
		else while(n-- > 0) add(t, command("int", 0));
		p->binary = 0;
	}
	else if(!strcmp(name, "begin")) parse_environment(p, t);
	else if(!strcmp(name, "text") || !strcmp(name, "mathrm") ||
		!strcmp(name, "mathbf") || !strcmp(name, "textbf"))
	{
		read_braces(p, name);
		if(name[0]) add(t, text(name, 0));
	}
	else if(!strcmp(name, "quad") || !strcmp(name, "qquad"))
	{
		add(t, command("\\space", name[1] == 'q' ? 20 : 10));
		p->binary = 0;
	}
	else if(strcmp(name, "displaystyle") && strcmp(name, "limits") &&
		strcmp(name, "nolimits"))
	{
		/* Unknown: show it. This includes a stray \end */
		errors++;
		memmove(name + 1, name, strlen(name) + 1);
		name[0] = '\\';
		node = text(name, 0);
		if(node) node->error = 1;
		add(t, node);
	}
}

/* Read one item: a run of plain characters, a command, a script, a group */
static void parse_item(struct parser *p, struct target *t)
{
	int c = *p->s;

	/* Too deep: give up on the rest */
	if(p->depth >= TEX_PARSER_DEPTH)
	{
		errors++;
		p->s += strlen(p->s);
		return;
	}
	p->depth++;

	if(c == '\\')
	{
		p->s++;
		parse_command(p, t);
	}
	else if(c == '^' || c == '_')
	{
		p->s++;
		add(t, TeX_node_add_arg(command(c == '^' ? "\\sup" : "\\sub", 0),
			parse_arg(p)));
	}
	else if(c == '{')
	{
		/* A group on its own only matters for what gets a script */
		struct TeX_Env *env = TeX_env_primary();
		struct target g = { NULL, env };
		int binary = p->binary;

		p->s++;
		p->binary = 0;
		while(!at_end(p, '}'))
		{
			if(!env) { p->s++; continue; }
			parse_item(p, &g);
		}
		if(*p->s) p->s++;
		else errors++;
		p->binary = binary;

		struct TeX_Node *node = env ? TeX_node_env(env) : NULL;
		if(env && !node) env->free(env);
		add(t, node);
		p->binary = 1;
	}
	else if(c == '}' || c == '&')
	{
		errors += (c == '}');
		p->s++;
	}
	else if(c == '-' || c == '+' || c == '=' || c == '<' || c == '>')
	{
		char str[2] = { c, 0 };
		int sign = (c == '-' || c == '+') && !p->binary;
		p->s++;
		add(t, text(c == '-' ? "−" : str, sign ? 0 : 2));
		p->binary = 0;
	}
	else
	{
		/* Plain text; "′" is longer than "'" */
		char str[TEX_PARSER_BUFSIZE];
		int n = 0;

		while(*p->s && !strchr("\\^_{}&-+=<> \n\t\r]", *p->s) &&
			n < TEX_PARSER_BUFSIZE - 5)
		{
			int length = *p->s == '\'' ? 3 : utf8_length(p->s);
			memcpy(str + n, *p->s == '\'' ? "′" : p->s, length);
			p->s += utf8_length(p->s);
			n += length;
		}
		if(!n) str[n++] = *p->s++;
		str[n] = 0;
		add(t, text(str, 0));
		p->binary = !strchr("([,;:/*", str[n - 1]);
	}

	p->depth--;
}

/* parse(): Parse into a TeX environment */
struct TeX_Env *parse(char const *str)
{
	struct parser p = { str ? str : "", 0, 0 };
	struct target t = { NULL, TeX_env_primary() };

	errors = 0;
	if(!t.env) return NULL;

	while(!at_end(&p, 0)) parse_item(&p, &t);
	return t.env;
}
