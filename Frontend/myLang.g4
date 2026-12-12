grammar myLang;

// Parser rule

program: NEWLINE* decl (NEWLINE+ decl)* NEWLINE* EOF;
decl: (vardecl | funcdecl | tabledecl);
vardecl: DECLNAME ':' TYPE ':=' expression;
tabledecl: DECLNAME ':' TYPE '[' IMM64 ']' '[' IMM64 ']';
funcdecl: DECLNAME ':' '(' (arg (',' arg)*)? ')' '->' rettype ':=' block;
rettype: TYPE | 'nothing';
arg: DECLNAME ':' TYPE;
block: '{' NEWLINE* (stmt (NEWLINE+ stmt)* NEWLINE*)? '}';
stmt: ('@'DECLNAME':') stmtbody? | stmtbody;
stmtbody: intrinsic | return | block | ifthen | jmpto | vardecl | tabledecl | assignment | expression | assert_; 
return: 'return' expression?;
assignment: lvalue '=' expression;
lvalue: DECLNAME ('[' expression ']' '[' expression ']')?;
expression: expression op0 expr0 | expr0;
op0: '&&';
expr0: expr0 op1 expr1 | expr1; 
op1: '<' | '>=';
expr1: expr1 op2 expr2 | expr2;
op2: '+' | '-';
expr2: expr2 op3 expr3 | expr3;
op3: '*' | '/';
expr3: op4? expr4;
op4: '+' | '-';
expr4: '(' expression ')' | value;
value: IMM64 | FIMM64 | funccall | DECLNAME ('[' expression ']' '[' expression ']')?;
funccall: DECLNAME '(' expression* ')';
assert_: 'assert' '$' expression '==' '$' expression;
ifthen: 'if' expression 'then' block;
jmpto: 'jumpto' DECLNAME;
intrinsic: putpixel | fsat | flush | fsin | innergrid | hasscroll | getscroll | hasclick | getclick | ftone | exchg | int2float | float2int;
putpixel: '__putpixel' '(' expression ',' expression ',' expression ')';
fsat: '__fsat' '(' '&'lvalue ')';
fsin: '__fsin' '(' '&'lvalue ',' expression ')';
flush: '__flush' '(' ')';
innergrid: '__innergrid' '(' '&'lvalue ',' '&'lvalue ',' expression ',' expression ')';
hasscroll: '__hasscroll' '(' '&'lvalue')';
getscroll: '__getscroll' '(' '&'lvalue ')';
hasclick: '__hasclick' '(' '&'lvalue ')';
getclick: '__getclick' '(' '&'lvalue ',' '&'lvalue ')';
ftone: '__ftone' '(' '&'lvalue ',' expression ')';
exchg: '__exchg' '(' '&'lvalue ',' '&'lvalue ')';
int2float: '__int2float' '(' '&'lvalue ',' expression ')';
float2int: '__float2int' '(' '&'lvalue ',' expression ')';

// Lexer rules
TYPE: 'i64' | 'f64';
DECLNAME: [a-zA-Z_]([a-zA-Z0-9][a-zA-Z_0-9]*)? | [a-zA-Z][a-zA-Z_0-9]*;
NEWLINE: ('\r'? '\n' [ \t]*)+; 
IMM64: [+-]?[0-9]+;
FIMM64: [+-]?[0-9]+([\\.][0-9]+)?([eE][+-]?[1-9][0-9]*)?;
WS: [ \t]+ -> skip;
COMMENT: '#' ~[\r\n]* -> skip;