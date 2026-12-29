/* What the parts of a circuit are: netlist() writes it for SPICE, and part_open()
   is the form of the editor with their parameters */
#include "schema.h"
#include <string.h>

/* The module's own variables. The Python code is only compiled when it's needed. */
static mp_obj_t module, code_dict;

static mp_obj_t text_object(char const *str)
{
    return mp_obj_new_str(str, strlen(str));
}

/* read(text) -> (parts, places). Each part is (letter, option, name, value,
   parameters, nets), and places are where the nets are. Net 0 is the ground.
   Parts without a name have letter "", and option is "gnd", "vcc"... */
static mp_obj_t read_circuit(mp_obj_t text)
{
    static char const others[][5] = { "gnd", "vcc", "node", "text" };
    circuit_t *c = get_circuit(text);
    short (*net)[CIRCUIT_TERMINALS] = m_malloc(sizeof(short) * CIRCUIT_TERMINALS
        * CIRCUIT_PARTS);
    place_t *place = m_malloc(sizeof *place * CIRCUIT_NETS);
    if(!net || !place)
        mp_raise_msg((mp_obj_type_t *)mp_load_global(MP_QSTR_MemoryError), NULL);
    int count = circuit_nets(c, net, place);

    mp_obj_t lists[2] = { mp_obj_new_list(0, NULL), mp_obj_new_list(0, NULL) };
    for(int i = 0; i < c->parts; i++) {
        part_t const *p = &c->part[i];
        char letter[2] = { circuit_letter(p->kind), 0 };
        int n = circuit_terminals(p);
        mp_obj_t part[6], nets[CIRCUIT_TERMINALS];
        if(p->kind == PART_NODE)
            n = 1;
        for(int k = 0; k < n; k++)
            nets[k] = mp_obj_new_int(net[i][k]);
        part[0] = text_object(letter);
        part[1] = text_object(letter[0] ? circuit_option(p->kind, p->option) :
            others[p->kind - PART_GND]);
        part[2] = text_object(p->name);
        part[3] = text_object(p->value);
        part[4] = text_object(p->params);
        part[5] = mp_obj_new_tuple(n, nets);
        mp_obj_list_append(lists[0], mp_obj_new_tuple(6, part));
    }
    for(int i = 0; i <= count; i++) {
        mp_obj_t at[2] = { mp_obj_new_int(place[i].x), mp_obj_new_int(place[i].y) };
        mp_obj_list_append(lists[1], mp_obj_new_tuple(2, at));
    }
    return mp_obj_new_tuple(2, lists);
}
static MP_DEFINE_CONST_FUN_OBJ_1(read_obj, read_circuit);

/* words(letter) -> list with the options of a kind of part */
static mp_obj_t words(mp_obj_t letter)
{
    char const *str = mp_obj_str_get_str(letter);
    mp_obj_t list = mp_obj_new_list(0, NULL);
    for(int kind = 0; kind < PART_GND; kind++)
        for(int i = 0; circuit_letter(kind) == str[0] && i < circuit_options(kind); i++)
            mp_obj_list_append(list, text_object(circuit_option(kind, i)));
    return list;
}
static MP_DEFINE_CONST_FUN_OBJ_1(words_obj, words);

/* put(editor, text, i, name, option, value, parameters): change part i of the
   circuit in an editor. The option is a number. */
static mp_obj_t put(size_t n_args, mp_obj_t const *args)
{
    (void)n_args;
    circuit_t *c = get_circuit(args[1]);
    int i = get_int(args[2]), option = get_int(args[4]);
    char const *name = mp_obj_str_get_str(args[3]);
    char const *value = mp_obj_str_get_str(args[5]);
    char const *params = mp_obj_str_get_str(args[6]);
    if(i < 0 || i >= c->parts)
        return mp_const_none;
    part_t *p = &c->part[i];
    if(strlen(name) >= sizeof p->name || strlen(params) >= sizeof p->params)
        mp_raise_ValueError(MP_ERROR_TEXT("There's no space for more parameters"));
    if(option < 0 || option >= circuit_options(p->kind))
        return mp_const_none;
    strcpy(p->name, name);
    strcpy(p->params, params);
    p->option = option;
    set_value(p, value);
    editor_store(mp_obj_get_int(args[0]), c);
    return mp_const_none;
}
static MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(put_obj, 7, 7, put);

static void start_code(void)
{
    static char const code[] =
        "import math\n"
        /* Parameters for each kind of part, with their label, unit and default.
           The ones for a transistor or diode have their names from SPICE. */
        "AC=(('ac','AC analysis','',1),)\n"
        "SINE=(('off','Offset','',0),('freq','Frequency','Hz',50))+AC\n"
        "PULSE=(('low','Low level','V',0),('delay','Delay','s',0),('rise','Rise time','s',1e-6),"
            "('fall','Fall time','s',1e-6),('width','Width','s',1e-3),('period','Period','s',2e-3))+AC\n"
        "START=(('ic','Starts at','',0),)\n"
        "RS=(('rs','Resistance','ohm',0),('cjo','Capacitance','F',0))\n"
        "BJT=(('bf','Current gain','',100),('is','Saturation current','A',1e-14),"
            "('vaf','Early voltage','V',0),('cje','B-E capacitance','F',0),('cjc','B-C capacitance','F',0))\n"
        "def mos(v):return(('vto','Threshold','V',v),('kp','Kp (A/V^2)','',2e-4),"
            "('lambda','Lambda (1/V)','',0),('w','Width','m',1e-4),('l','Length','m',1e-6))\n"
        "def diode(i,n):return(('is','Saturation current','A',i),('n','Emission coeff.','',n))+RS\n"
        "JFET=(('vto','Threshold','V',-2),('beta','Beta (A/V^2)','',1e-3),('lambda','Lambda (1/V)','',0))\n"
        "SPEC={'L':START,'C':START,'Vdc':(('ac','AC analysis','',0),),'Idc':(('ac','AC analysis','',0),),"
            "'Vac':SINE,'Iac':SINE,'Vpulse':PULSE,'D':diode(1e-14,1),'Dschottky':diode(1e-6,1),'Dzener':diode(1e-14,1),"
            "'Dled':(('vf','Voltage at 10mA','V',2),)+RS,'Q':BJT,'Mnmos':mos(1),'Mpmos':mos(-1),'J':JFET,"
            "'U':(('gain','Gain','',1e5),('gbw','Bandwidth','Hz',1e6),('max','Highest output','V',12),('min','Lowest output','V',-12)),"
            "'S':(('t','Changes at','s',0),('ron','Closed','ohm',1e-3),('roff','Open','ohm',1e15)),"
            "'T':(('l','Inductance','H',1),('k','Coupling','',.999))}\n"
        "VALUE={'R':('Resistance','ohm'),'L':('Inductance','H'),'C':('Capacitance','F'),'V':('Voltage','V'),"
            "'Vac':('Amplitude','V'),'Vpulse':('High level','V'),'I':('Current','A'),'Iac':('Amplitude','A'),"
            "'Dzener':('Zener voltage','V'),'T':('Ratio',None)}\n"
        "def spec(k,o):return SPEC.get(k+o,SPEC.get(k,()))\n"
        "def value(k,o):return VALUE.get(k+o,VALUE.get(k,('Label',None)))\n"
        "def split(s):\n"
        " d={}\n"
        " for w in s.split():\n"
        "  i=w.find('=')\n"
        "  if i<1:raise ValueError('Mistake at '+w)\n"
        "  d[w[:i].lower()]=w[i+1:]\n"
        " return d\n"
        "def real(s,unit,who):\n"
        " if not s:raise ValueError(who+' has no value')\n"
        " try:x=evaluate(s,unit or '')\n"
        " except ValueError as e:raise ValueError(who+': '+str(e))\n"
        " if isinstance(x,complex):raise ValueError(who+' must be a real number')\n"
        " return x\n"
        /* ---- form ---- */
        "def label(w):return 'Schott.' if w=='schottky' else w.upper() if len(w)<4 or w in('nmos','pmos') else w[0].upper()+w[1:]\n"
        "def part(editor,text,i):\n"
        " parts=read(text)[0]\n"
        " k,o,name,val,given,_=parts[i]\n"
        " given=split(given)\n"
        " options=words(k)\n"
        " labels=[label(w) if w else 'Normal' for w in options]\n"
        " v={'Name':name,'Type':labels[options.index(o)]}\n"
        " used=[p[2] for p in parts if p[2]!=name]\n"
        " every=[p[0] for w in options for p in spec(k,w)]\n"
        " fields=[]\n"
        " state=[o,val]\n"
        " def named(s):\n"
        "  if s[:1].upper()!=k:raise ValueError('It must start with '+k)\n"
        "  for c in s:\n"
        "   if not(c.isalpha() or c.isdigit() or c=='_') or ord(c)>127 or len(s)>7:raise ValueError('Up to 7 letters or digits')\n"
        "  if s in used or s in('wire','text'):raise ValueError('This name is already used')\n"
        "  return s\n"
        " def labelled(s):\n"
        "  if '=' in s or len(s)>15:raise ValueError('Up to 15 letters, without =')\n"
        "  return s.strip()\n"
        " def load():\n"
        "  l,u=value(k,state[0])\n"
        "  if u is None:\n"
        "   t=(str,labelled)\n"
        "   v['Value']=state[1]\n"
        "  else:\n"
        "   f,g,_=number(u,6)\n"
        "   t=(lambda x:'' if x is None else f(x),g,u)\n"
        "   try:v['Value']=real(state[1],u,'')\n"
        "   except ValueError:v['Value']=None\n"
        "  a=[(l,'Value',t)]\n"
        "  if len(labels)>1:a.append(('Type','Type',labels))\n"
        "  for p,l,u,d in spec(k,state[0]):\n"
        "   a.append((l,p,number(u,6)))\n"
        "   try:v[p]=real(given.get(p),u,'')\n"
        "   except ValueError:v[p]=d\n"
        "  a.append(('Name','Name',(str,named)))\n"
        "  fields[:]=a\n"
        " def changed(key):\n"
        "  now=spec(k,state[0])\n"
        "  if key=='Type':\n"
        "   state[0]=options[labels.index(v['Type'])]\n"
        "   load()\n"
        "   now=spec(k,state[0])\n"
        "  elif key=='Value':\n"
        "   u=value(k,state[0])[1]\n"
        "   state[1]=v[key] if u is None else si(v[key],6,u,True)\n"
        /* Only what isn't as usual is written */
        "  for p,_,u,d in now:\n"
        "   if key==p:\n"
        "    given.pop(p,None)\n"
        "    if v[p]!=d:given[p]=si(v[p],6,'',True)\n"
        "  now=[p[0] for p in now]\n"
        "  put(editor,text,i,v['Name'],options.index(state[0]),state[1],"
            "' '.join([p+'='+given[p] for p in sorted(given) if p in now or p not in every]))\n"
        " load()\n"
        " form('PARAMETERS',fields,v,changed)\n"
        /* ---- netlist ---- */
        "def netlist(circuit,analyses=''):\n"
        " parts,places=read(circuit)\n"
        " net=['0']+['']*(len(places)-1)\n"
        " title=['']*len(net)\n"
        " lines=['* kui']\n"
        " models=[]\n"
        " signals=[]\n"
        " names=[]\n"
        /* Pairs of nets that a direct current can go between */
        " direct=[]\n"
        " starts=False\n"
        " if len([1 for p in parts if p[1]=='gnd'])==0:raise ValueError('The circuit needs a ground')\n"
        " for k,o,_,val,_,n in parts:\n"
        "  if o in('node','vcc') and val and n[0]:\n"
        "   n=n[0]\n"
        "   t=val.lower()\n"
        "   if not title[n] or o=='node':\n"
        "    title[n]=val\n"
        "    if t not in net and t!='gnd' and not[1 for c in t if not('a'<=c<='z' or '0'<=c<='9' or c=='_')]:net[n]=t\n"
        " i=0\n"
        " for n in range(1,len(net)):\n"
        "  while not net[n]:\n"
        "   i+=1\n"
        "   if str(i) not in net:net[n]=str(i)\n"
        "  if not title[n]:title[n]=' '.join([p[2] for p in parts if n in p[5]][:2])\n"
        "  signals.append((title[n],'v(%s)'%net[n],'V',1,places[n]))\n"
        /* The ones with a label are first */
        " own=[p[3] for p in parts if p[1]=='node']\n"
        " signals=[s for s in signals if s[0] in own]+[s for s in signals if s[0] not in own]\n"
        " def add(*a):lines.append(' '.join([a if isinstance(a,str) else '%.9g'%a for a in a]))\n"
        /* SPICE can't calculate loops of coils and sources, so a coil that closes
           one gets a small resistance */
        " loop=list(range(len(net)))\n"
        " def closes(a,b):\n"
        "  a,b=loop[a],loop[b]\n"
        "  for i in range(len(loop)):\n"
        "   if loop[i]==b:loop[i]=a\n"
        "  return a==b\n"
        " def coil(m,a,b,x,*ic):\n"
        "  if closes(a,b):\n"
        "   add('r_'+m,net[a],'i_'+m,1e-3)\n"
        "   add(m,'i_'+m,net[b],x,*ic)\n"
        "  else:add(m,net[a],net[b],x,*ic)\n"
        " for k,o,_,_,_,n in parts:\n"
        "  if k=='V':closes(n[0],n[1])\n"
        "  if o=='vcc':closes(0,n[0])\n"
        " supplies=[]\n"
        " for k,o,name,val,given,n in parts:\n"
        "  if o=='vcc' and n[0] not in supplies:\n"
        "   supplies.append(n[0])\n"
        "   add('v_supply%d'%len(supplies),net[n[0]],'0',real(val,'V','The supply'))\n"
        "   direct.append((0,n[0]))\n"
        "  if not k:continue\n"
        "  m=name.lower()\n"
        "  if m in names:raise ValueError('There are two parts '+name)\n"
        "  names.append(m)\n"
        "  if [1 for c in m if not('a'<=c<='z' or '0'<=c<='9' or c=='_')]:raise ValueError('Only letters and digits in '+name)\n"
        "  given=split(given)\n"
        "  g={}\n"
        "  for p,_,u,d in spec(k,o):g[p]=real(given.pop(p),u,name) if p in given else d\n"
        "  u=value(k,o)[1]\n"
        "  x=real(val,u,name) if u is not None else 0\n"
        "  a=[net[i] for i in n]\n"
        "  if k in'RLC' and x<=0:raise ValueError(name+' must be more than 0')\n"
        "  if k in'RLVDT':direct.append(n[:2])\n"
        "  if k in'MJQ':direct.append(n[1:])\n"
        "  if k=='Q':direct.append(n[:2])\n"
        "  if given and k not in'DQMJ':raise ValueError(name+' has no parameter '+list(given)[0])\n"
        "  ic=()\n"
        "  if g.get('ic'):\n"
        "   ic=('ic=%.9g'%g['ic'],)\n"
        "   starts=True\n"
        "  if k=='R':\n"
        "   add(m,a[0],a[1],x)\n"
        "   if n[0]!=n[1]:signals.append((name,'v(%s,%s)'%(a[0],a[1]) if n[0] else 'v(%s)'%a[1],'A',(1 if n[0] else -1)/x,None))\n"
        "  elif k=='L':\n"
        "   coil(m,n[0],n[1],x,*ic)\n"
        "   signals.append((name,'i(%s)'%m,'A',1,None))\n"
        "  elif k in'VI':\n"
        "   if o=='ac':add(m,a[0],a[1],'dc',g['off'],'ac',g['ac'],'sin(',g['off'],x,g['freq'],')')\n"
        "   elif o=='pulse':add(m,a[0],a[1],'dc',g['low'],'ac',g['ac'],'pulse(',g['low'],x,g['delay'],g['rise'],g['fall'],g['width'],g['period'],')')\n"
        "   else:add(m,a[0],a[1],'dc',x,'ac',g.get('ac',0))\n"
        /* The current that comes out of the + */
        "   if k=='V':signals.append((name,'i(%s)'%m,'A',-1,None))\n"
        "  elif k in'CDQMJ':\n"
        /* A source without voltage measures the current of the anode, collector or
           drain. That's at the top, or at the bottom for the P types. */
        "   p=o[:1]=='p' and k in'QMJ'\n"
        "   i=0 if k in'CD' else 2 if p else 1\n"
        "   add('v_'+m,a[i],'i_'+m,0)\n"
        "   signals.append((name,'i(v_%s)'%m,'A',-1 if p else 1,None))\n"
        "   a[i]='i_'+m\n"
        "   if k=='C':\n"
        "    add(m,a[0],a[1],x,*ic)\n"
        "    continue\n"
        "   t={'D':'d','M':o,'Q':o,'J':o}[k]\n"
        "   if p:a[1],a[2]=a[2],a[1]\n"
        "   if k=='D':add(m,a[0],a[1],'m_'+m)\n"
        "   elif k=='Q':add(m,a[1],a[0],a[2],'m_'+m)\n"
        "   elif k=='J':add(m,a[1],a[0],a[2],'m_'+m)\n"
        "   else:\n"
        "    add(m,a[1],a[0],a[2],a[2],'m_'+m,'w=%.9g'%g.pop('w'),'l=%.9g'%g.pop('l'))\n"
        "    t+='(level=1'\n"
        /* An LED has the current of 10 mA at its voltage */
        "   if 'vf' in g:\n"
        "    g['is']=.01/math.exp(max(.1,min(20,g.pop('vf')-.01*g['rs']))/.0517)\n"
        "    g['n']=2\n"
        "   if o=='zener':g['bv']=x\n"
        "   for p in given:g[p]=real(given[p],'',name)\n"
        "   if '(' not in t:t+='('\n"
        /* 0 is none for these */
        "   models.append('.model m_%s %s %s)'%(m,t,' '.join(['%s=%.9g'%(p,g[p]) for p in sorted(g) if g[p] or p in given or p=='vto'])))\n"
        "  elif k=='U':\n"
        /* A current that charges a capacitor. More of it goes away over the
           highest and under the lowest output, and the output follows. */
        "   if g['max']<=g['min'] or g['gain']<=0 or g['gbw']<=0:raise ValueError(name+' has impossible limits')\n"
        "   x='x_'+m\n"
        "   lines.append('b_%s 0 %s i=%.9g*(v(%s)-v(%s))-10*uramp(v(%s)-(%.9g))+10*uramp((%.9g)-v(%s))'%(m,x,g['gain']/1e6,a[1],a[0],x,g['max'],g['min'],x))\n"
        "   add('r_'+m,x,'0',1e6)\n"
        "   add('c_'+m,x,'0',g['gain']/(2e6*math.pi*g['gbw']))\n"
        "   add('e_'+m,a[2],'0',x,'0',1)\n"
        "   direct.append((0,n[2]))\n"
        "  elif k=='S':\n"
        "   if g['ron']<=0 or g['roff']<=0:raise ValueError(name+' must be more than 0')\n"
        "   if g['t']>0:\n"
        "    add(m,a[0],a[1],'x_'+m,'0','m_'+m)\n"
        "    add('v_'+m,'x_'+m,'0',*(['pulse(']+([1,0] if o=='closed' else [0,1])+[g['t'],1e-6,1e-6,')']))\n"
        "    models.append('.model m_%s sw(vt=.5 vh=.1 ron=%.9g roff=%.9g)'%(m,g['ron'],g['roff']))\n"
        "   else:add('r_'+m,a[0],a[1],g['ron' if o=='closed' else 'roff'])\n"
        "  elif k=='T':\n"
        "   w=val.split(':')\n"
        "   if not val or len(w)>2:raise ValueError(name+' needs a ratio such as 10:1')\n"
        "   r=1/real(w[0],'',name) if real(w[0],'',name) else 0\n"
        "   if len(w)>1:r*=real(w[1],'',name)\n"
        "   if r<=0 or g['l']<=0 or not 0<g['k']<1:raise ValueError(name+' has an impossible value')\n"
        "   coil('l1_'+m,n[0],n[1],g['l'])\n"
        "   coil('l2_'+m,n[2],n[3],g['l']*r*r)\n"
        "   add('k_'+m,'l1_'+m,'l2_'+m,g['k'])\n"
        "   direct.append(n[2:])\n"
        /* Every net needs a way to the ground for direct current. The lower end of
           a transformer is first, so that the voltage is at the upper one. */
        " near=[False]*len(net)\n"
        " for n in [0]+[p[5][3] for p in parts if p[0]=='T']+list(range(len(net))):\n"
        "  if near[n]:continue\n"
        "  near[n]=True\n"
        "  if n:add('r_%d'%n,net[n],'0',1e12)\n"
        "  more=True\n"
        "  while more:\n"
        "   more=False\n"
        "   for a,b in direct:\n"
        "    if near[a]!=near[b]:near[a]=near[b]=more=True\n"
        " lines+=models\n"
        " for l in analyses.split('\\n'):\n"
        "  if starts and l.strip()[:5].lower()=='.tran':l+=' uic'\n"
        "  if l.strip():lines.append(l)\n"
        " lines.append('.end')\n"
        " return '\\n'.join(lines),signals\n";
    qstr const names[] = { MP_QSTR_si, MP_QSTR_evaluate, MP_QSTR_number,
        MP_QSTR_form };
    if(code_dict)
        return;
    mp_obj_t dict = mp_obj_new_dict(40);
    for(int i = 0; i < 4; i++) {
        mp_obj_t name = MP_OBJ_NEW_QSTR(names[i]);
        mp_obj_dict_store(dict, name, mp_obj_subscr(module, name, MP_OBJ_SENTINEL));
    }
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_read), MP_OBJ_FROM_PTR(&read_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_words), MP_OBJ_FROM_PTR(&words_obj));
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_put), MP_OBJ_FROM_PTR(&put_obj));
    mp_obj_t args[2] = { mp_obj_new_str(code, sizeof code - 1), dict };
    mp_call_function_n_kw(mp_load_global(MP_QSTR_exec), 2, 0, args);
    /* Python must not free it */
    mp_obj_dict_store(module, MP_OBJ_NEW_QSTR(MP_QSTR__netlist), dict);
    code_dict = dict;
}

/* netlist(circuit, analyses="") -> (text, signals): a circuit for SPICE. Each
   signal is (name, signal of SPICE, unit, factor, place). */
static mp_obj_t netlist(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    start_code();
    return forward(code_dict, MP_QSTR_netlist, n_args, args, kw_args);
}
static MP_DEFINE_CONST_FUN_OBJ_KW(netlist_obj, 0, netlist);

void part_open(unsigned int editor, mp_obj_t text, int i)
{
    start_code();
    mp_obj_t args[3] = { mp_obj_new_int(editor), text, mp_obj_new_int(i) };
    mp_call_function_n_kw(mp_obj_subscr(code_dict, MP_OBJ_NEW_QSTR(MP_QSTR_part),
        MP_OBJ_SENTINEL), 3, 0, args);
}

void netlist_init(void)
{
    mp_obj_t none = mp_const_none;
    module = mp_call_function_n_kw(mp_load_global(MP_QSTR_globals), 0, 0, &none);
    mp_store_global(MP_QSTR_netlist, MP_OBJ_FROM_PTR(&netlist_obj));
}
