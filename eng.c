/* Numbers for engineering: evaluate(), and the types number() and phasor() for
   form() and ask() */
#include "module.h"
#include "core/formula.h"

/* CODATA 2022, from https://physics.nist.gov/cuu/Constants */
static ui_constant_t const constants[] = {
    { "c", "", "299792458", "m/s", "Speed of light" },
    { "\x81", "0", "8.8541878188e-12", "F/m", "Vacuum permittivity" },
    { "\x80", "0", "1.25663706127e-6", "H/m", "Vacuum permeability" },
    { "Z", "0", "376.730313412", "ohm", "Impedance of vacuum" },
    { "q", "", "1.602176634e-19", "C", "Elementary charge" },
    { "k", "B", "1.380649e-23", "J/K", "Boltzmann constant" },
    { "h", "", "6.62607015e-34", "J s", "Planck constant" },
    { "\x83", "", "1.054571817e-34", "J s", "Reduced Planck constant" },
    { "N", "A", "6.02214076e23", "1/mol", "Avogadro constant" },
    { "R", "", "8.314462618", "J/(mol K)", "Gas constant" },
    { "F", "", "96485.33212", "C/mol", "Faraday constant" },
    { "\x82", "", "5.670374419e-8", "W/(m^2 K^4)", "Stefan-Boltzmann" },
    { "b", "", "2.897771955e-3", "m K", "Wien constant" },
    { "g", "", "9.80665", "m/s^2", "Gravity of Earth" },
    { "G", "", "6.6743e-11", "m^3/(kg s^2)", "Gravitational constant" },
    { "m", "e", "9.1093837139e-31", "kg", "Electron mass" },
    { "m", "p", "1.67262192595e-27", "kg", "Proton mass" },
    { "m", "n", "1.67492750056e-27", "kg", "Neutron mass" },
    { "u", "", "1.66053906892e-27", "kg", "Atomic mass unit" },
    { "a", "0", "5.29177210544e-11", "m", "Bohr radius" },
    { "\x80", "B", "9.2740100657e-24", "J/T", "Bohr magneton" },
    { "\x84", "", "7.2973525643e-3", "", "Fine structure constant" },
    { "R", "\x86", "10973731.568157", "1/m", "Rydberg constant" },
    { "\x85", "0", "2.067833848e-15", "Wb", "Magnetic flux quantum" },
    { "K", "J", "4.835978484e14", "Hz/V", "Josephson constant" },
    { "R", "K", "25812.80745", "ohm", "Von Klitzing constant" },
    { "atm", "", "101325", "Pa", "Standard atmosphere" },
};

/* The module's own variables. The Python code is only compiled when it's needed,
   as that takes a while. */
static mp_obj_t module, exec, code_dict;

static void start_code(void)
{
    /* The expression is read from left to right, with a stack of values and one of
       operators. There's no recursion, as many brackets would fill the calculator's
       stack and crash it. */
    static char const code[] =
        "import math,cmath\n"
        "PREFIX={'a':'-18','f':'-15','p':'-12','P':'-12','n':'-9','N':'-9','u':'-6',"
            "'U':'-6','m':'-3','k':'3','K':'3','M':'6','G':'9','T':'12'}\n"
        "UNITS=('','V','A','F','H','Hz','ohm','s','W','S')\n"
        "CONST={'pi':math.pi,'e':math.e,'i':1j,'j':1j,'deg':math.pi/180}\n"
        "NAMES=('sqrt','sin','cos','tan','asin','acos','atan','log','ln','exp','abs')\n"
        "PRIORITY={'<':1,'+':2,'-':2,'*':3,'/':3,'^':6}\n"
        "def function(f,x):\n"
        " if f=='abs':return abs(x)\n"
        " if f=='log':return function('ln',x)/math.log(10)\n"
        " t='Not possible: '+f\n"
        " if f=='ln':f='log'\n"
        " if not isinstance(x,complex):\n"
        "  try:return getattr(math,f)(x)\n"
        "  except ValueError:\n"
        "   if f not in('sqrt','log') or x==0:raise ValueError(t)\n"
        " if f=='tan':return cmath.sin(x)/cmath.cos(x)\n"
        " if not hasattr(cmath,f):raise ValueError(t)\n"
        " return getattr(cmath,f)(x)\n"
        /* Root with any index. Odd ones of negative numbers are real. */
        "def root(n,x):\n"
        " if isinstance(n,complex) or isinstance(x,complex):return x**(1/n)\n"
        " s=1\n"
        " if x<0:\n"
        "  if n%2!=1:return complex(x)**(1/n)\n"
        "  s=-1\n"
        "  x=-x\n"
        " y=x**(1/n)\n"
        /* 1/3 is rounded, but the root of 64 is 4 */
        " if abs(n)<99 and y<1e9 and float(round(y))**n==x:y=float(round(y))\n"
        " return s*y\n"
        "def evaluate(s,unit=''):\n"
        " v=[]\n"
        " o=[]\n"
        /* Calculate the last operator */
        " def last():\n"
        "  _,f=o.pop()\n"
        "  b=v.pop()\n"
        "  if f=='neg':b=-b\n"
        "  elif f in NAMES:b=function(f,b)\n"
        "  else:\n"
        "   a=v.pop()\n"
        "   if f=='+':b=a+b\n"
        "   elif f=='-':b=a-b\n"
        "   elif f=='*':b=a*b\n"
        "   elif f=='/':b=a/b\n"
        "   elif f=='^':b=a**b\n"
        "   elif f=='root':b=root(a,b)\n"
        "   else:\n"
        "    if isinstance(b,complex):raise ValueError('The angle must be real')\n"
        "    b=a*cmath.rect(1,b*math.pi/180)\n"
        "  v.append(b)\n"
        " def operator(p,f):\n"
        "  while o and (o[-1][0]>p or o[-1][0]==p and f!='^'):last()\n"
        "  o.append((p,f))\n"
        " want=True\n"
        " number=False\n"
        " i=0\n"
        " n=len(s)\n"
        " def letters(i):\n"
        "  k=i\n"
        "  while k<n and s[k].isalpha():k+=1\n"
        "  return s[i:k]\n"
        " def digits(i):\n"
        "  while i<n and s[i].isdigit():i+=1\n"
        "  return i\n"
        " while i<n:\n"
        "  c=s[i]\n"
        "  if c==' ':i+=1\n"
        "  elif c.isdigit() or c=='.':\n"
        /* A product without a sign goes before a division: 1/2pi is 1/(2*pi) */
        "   if number:raise ValueError('Missing sign after a number')\n"
        "   if not want:operator(4,'*')\n"
        "   k=digits(i)\n"
        "   point=k<n and s[k]=='.'\n"
        "   if point:k=digits(k+1)\n"
        "   t=s[i:k]\n"
        "   if t=='.':raise ValueError('Mistake at .')\n"
        "   exp=''\n"
        "   if k<n and s[k] in'eE':\n"
        "    m=k+1+(s[k+1:k+2] in('+','-'))\n"
        "    if digits(m)>m:\n"
        "     exp=s[k+1:digits(m)]\n"
        "     k=digits(m)\n"
        "   l=letters(k)\n"
        "   if l and l.lower() not in CONST and l.lower() not in NAMES and l!='root':\n"
        "    r=l[1:]\n"
        "    if l==unit or l in UNITS:k+=len(l)\n"
        "    elif l[0] in PREFIX and (r==unit or r in UNITS or r in('i','j')):\n"
        "     k+=1\n"
        "     m=digits(k)\n"
        /* 4k7 is 4.7k */
        "     if not r and m>k and not point and not exp:\n"
        "      t+='.'+s[k:m]\n"
        "      k=m\n"
        /* Read it together with the prefix, as a product could be rounded */
        "     exp=str(int(exp or 0)+int(PREFIX[l[0]]))\n"
        "     if r not in('i','j'):k+=len(r)\n"
        "    else:raise ValueError('Unknown: '+l)\n"
        "   v.append(float(t+'e'+(exp or '0')))\n"
        "   want=False\n"
        "   i=k\n"
        "   number=True\n"
        "   continue\n"
        "  elif c.isalpha():\n"
        "   number=False\n"
        "   l=letters(i)\n"
        "   if l=='root' and not want:\n"
        "    operator(7,l)\n"
        "    want=True\n"
        "    i+=4\n"
        "    continue\n"
        "   if not want:operator(4,'*')\n"
        "   i+=len(l)\n"
        "   if not want and (l==unit or l in UNITS):v.append(1)\n"
        "   elif l.lower() in CONST:v.append(CONST[l.lower()])\n"
        "   elif l.lower() in NAMES:\n"
        "    while s[i:i+1]==' ':i+=1\n"
        "    if s[i:i+1]!='(':raise ValueError('Missing ( after '+l)\n"
        "    o.append((9,l.lower()))\n"
        "    want=True\n"
        "    continue\n"
        "   else:raise ValueError('Unknown: '+l)\n"
        "   want=False\n"
        "  else:\n"
        "   i+=1\n"
        "   number=False\n"
        "   if c=='(':\n"
        "    if not want:operator(4,'*')\n"
        "    o.append((0,c))\n"
        "    want=True\n"
        "   elif c==')' and not want:\n"
        "    while o and o[-1][1]!='(':last()\n"
        "    if not o:raise ValueError('Missing (')\n"
        "    o.pop()\n"
        "    if o and o[-1][1] in NAMES:last()\n"
        "   elif c in PRIORITY and not want:\n"
        "    operator(PRIORITY[c],c)\n"
        "    want=True\n"
        "   elif c=='-':o.append((5,'neg'))\n"
        "   elif c!='+':raise ValueError('Mistake at '+c)\n"
        " if want:raise ValueError('Something is missing')\n"
        " while o:\n"
        "  if o[-1][1]=='(':raise ValueError('Missing )')\n"
        "  last()\n"
        " x=v.pop()\n"
        " if not abs(x)<1e300:raise ValueError('Too large')\n"
        " return x\n"
        "def number(unit='',digits=4):\n"
        " def parse(t):\n"
        "  x=evaluate(t,unit)\n"
        "  if isinstance(x,complex):\n"
        "   if abs(x.imag)>1e-12*abs(x):raise ValueError('This must be a real number')\n"
        "   x=x.real\n"
        "  return x\n"
        " return lambda v:si(v,digits,unit,True),parse,unit\n"
        "def phasor(unit='',digits=4,polar=False):\n"
        " def show(v):\n"
        "  v=complex(v)\n"
        "  a=abs(v)\n"
        "  e=' '+unit if unit else ''\n"
        "  if polar:return '%s<%s%s'%(si(a,digits,'',True),"
            "si(math.degrees(math.atan2(v.imag,v.real)) if a else 0,digits,'deg',True)[:-3],e)\n"
        /* Rounding leaves very small parts */
        "  r,x=[0 if abs(p)<1e-12*a else p for p in(v.real,v.imag)]\n"
        "  if not x:return si(r,digits,'',True)+e\n"
        "  t='j'+si(abs(x),digits,'',True)+e\n"
        "  if x<0:t='-'+t\n"
        "  return si(r,digits,'',True)+('+' if x>0 else '')+t if r else t\n"
        " return show,lambda t:complex(evaluate(t,unit)),unit\n";
    if(code_dict)
        return;
    mp_obj_t dict = mp_obj_new_dict(20);
    mp_obj_dict_store(dict, MP_OBJ_NEW_QSTR(MP_QSTR_si), mp_obj_subscr(module,
        MP_OBJ_NEW_QSTR(MP_QSTR_si), MP_OBJ_SENTINEL));
    mp_obj_t args[2] = { mp_obj_new_str(code, sizeof code - 1), dict };
    mp_call_function_n_kw(exec, 2, 0, args);
    /* Python must not free it */
    mp_obj_dict_store(module, MP_OBJ_NEW_QSTR(MP_QSTR__eng), dict);
    code_dict = dict;
}

/* evaluate(text) -> float or complex, such as "4.7k", "2*pi*50" or "10<45" */
static mp_obj_t evaluate(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    start_code();
    return forward(code_dict, MP_QSTR_evaluate, n_args, args, kw_args);
}
static MP_DEFINE_CONST_FUN_OBJ_KW(evaluate_obj, 0, evaluate);

/* number(unit="", digits=4): type for real numbers */
static mp_obj_t number(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    start_code();
    return forward(code_dict, MP_QSTR_number, n_args, args, kw_args);
}
static MP_DEFINE_CONST_FUN_OBJ_KW(number_obj, 0, number);

/* phasor(unit="", digits=4, polar=False): type for complex numbers */
static mp_obj_t phasor(size_t n_args, mp_obj_t const *args, mp_map_t *kw_args)
{
    start_code();
    return forward(code_dict, MP_QSTR_phasor, n_args, args, kw_args);
}
static MP_DEFINE_CONST_FUN_OBJ_KW(phasor_obj, 0, phasor);

mp_obj_t eng_number(mp_obj_t unit)
{
    return call1(MP_OBJ_FROM_PTR(&number_obj), unit);
}

/* Function that reads a real number or calculation */
mp_obj_t eng_parse(void)
{
    size_t n;
    mp_obj_t *functions, none = mp_const_none;
    mp_obj_get_array(mp_call_function_n_kw(MP_OBJ_FROM_PTR(&number_obj), 0, 0,
        &none), &n, &functions);
    return functions[1];
}

void eng_init(void)
{
    mp_obj_t none = mp_const_none;
    module = mp_call_function_n_kw(mp_load_global(MP_QSTR_globals), 0, 0, &none);
    exec = mp_load_global(MP_QSTR_exec);
    ui_formula_constants(constants, sizeof constants / sizeof *constants);
    mp_store_global(MP_QSTR_evaluate, MP_OBJ_FROM_PTR(&evaluate_obj));
    mp_store_global(MP_QSTR_number, MP_OBJ_FROM_PTR(&number_obj));
    mp_store_global(MP_QSTR_phasor, MP_OBJ_FROM_PTR(&phasor_obj));
}
