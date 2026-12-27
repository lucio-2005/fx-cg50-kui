#include <TeX/config.h>
#include <TeX/node.h>
#include <TeX/flow.h>
#include <TeX/env.h>
#include <TeX/classes.h>

#include <stdlib.h>
#include <string.h>

//---
//	Node creation and destruction functions
//---

#define special(node)				\
	((node)->type == TEX_NODECLASS_TEXT ||	\
	 (node)->type == TEX_NODECLASS_ENV)

/* TeX_node_text(): Make a text node */
struct TeX_Node *TeX_node_text(char const *utf8)
{
	struct TeX_Node *node = calloc(1, sizeof *node);
	if(!node) return NULL;

	/* TODO: Don't use strdup(); convert from utf8 instead */
	node->text = malloc(strlen(utf8) + 1);
	if(!node->text) { free(node); return NULL; }
	strcpy((void *)node->text, utf8);
	node->type = TEX_NODECLASS_TEXT;

	return node;
}

/* TeX_node_command(): Make a command node without arguments */
struct TeX_Node *TeX_node_command(char const *name)
{
	/* Get the class id from the class table */
	int type = TeX_class_find(name);
	if(type < 0) return NULL;

	struct TeX_Node *node = calloc(1, sizeof *node);
	if(!node) return NULL;

	node->type = type;
	node->next = NULL;
	return node;
}

/* TeX_node_add_arg(): Add an argument to a command node */
struct TeX_Node *TeX_node_add_arg(struct TeX_Node *node, struct TeX_Flow *arg)
{
	if(!arg) return node;
	if(!node) { TeX_flow_free(arg); return NULL; }

	/* Drop the argument if it's for a plain text or environment node */
	if(special(node))
	{
		TeX_flow_free(arg);
		return node;
	}

	/* Otherwise look up a free slot in the argument array of node */
	int i = 0;
	while(i < TEX_NODE_MAX_CHILDREN && node->args[i]) i++;

	if(i < TEX_NODE_MAX_CHILDREN) node->args[i] = arg;
	else TeX_flow_free(arg);

	return node;
}

/* TeX_node_env(): Make a environment node */
struct TeX_Node *TeX_node_env(struct TeX_Env *env)
{
	struct TeX_Node *node = calloc(1, sizeof *node);
	if(!node) return NULL;

	node->env = env;
	node->type = TEX_NODECLASS_ENV;

	return node;
}

/* TeX_node_free(): Free a TeX_Node and all its children */
void TeX_node_free(struct TeX_Node *node)
{
	/* Text nodes: free the allocated string */
	if(node->type == TEX_NODECLASS_TEXT) free(node->text);

	/* Environment nodes: free the environment */
	else if(node->type == TEX_NODECLASS_ENV) node->env->free(node->env);

	/* Class nodes: recursively free children */
	else for(int i = 0; i < TEX_NODE_MAX_CHILDREN; i++)
	{
		if(node->args[i]) TeX_flow_free(node->args[i]);
	}

	/* TODO: Extend with environment nodes */

	free(node);
}

//---
//	Layout and rendering
//---

/* TeX_node_layout(): Compute the layout of a node */
void TeX_node_layout(struct TeX_Node *node, int display)
{
	/* Font level of the node being computed */
	static int level = 0;
	struct TeX_Class const *class = TeX_class_of(node);
	int old_level = level;

	node->level = level;

	/* First compute the layout of the children */
	if(!special(node))
	for(int i = 0; i < TEX_NODE_MAX_CHILDREN; i++)
	{
		if(!node->args[i])
		{
			/* Hide nodes that lack an argument */
			if(i < class->arity) node->hidden = 1;
			continue;
		}

		/* Scripts and the index of roots use the small font */
		if(class->small_args & (1 << i)) level = 1;
		TeX_flow_layout(node->args[i], display);
		level = old_level;
	}

	/* Hidden nodes have no size */
	if(node->hidden) return;

	/* Then use the class' special layout computation function */
	class->layout(node, display);
}

/* TeX_node_render(): Render a node and its children */
void TeX_node_render(struct TeX_Node const * node, int x, int y, int color)
{
	/* Don't render hidden or invalid elements */
	if(node->hidden) return;

	/* For non trivial classes, use the class' special function */
	TeX_class_of(node)->render(node, x, y, color);
}
