%{
	/* Declarations section */
	#include <iostream>
	#include "data.hpp"
	#include "parser.tab.hpp"
	#include "hw3_output.hpp"
%}

%option yylineno
%option noyywrap

%%
void							{ return VOID; }
int								{ return INT; }
byte							{ return BYTE; }
b								{ return B; }
bool							{ return BOOL; }
and								{ return AND; }
or								{ return OR; }
not								{ return NOT; }
true							{ return TRUE; }
false							{ return FALSE; }
return							{ return RETURN; }
if								{ return IF; }
else							{ return ELSE; }
while							{ return WHILE; }
break							{ return BREAK; }
continue						{ return CONTINUE; }
;								{ return SC; }
,								{ return COMMA; }
\(								{ return LPAREN; }
\)								{ return RPAREN; }
\{								{ return LBRACE; }
\}								{ return RBRACE; }
=								{ return ASSIGN; }
(==|!=)							{ yylval = Node::Id(yytext); return EQUAL; }
(<=|>=|<|>)						{ yylval = Node::Id(yytext); return RELAT; }
\+								{ return ADD; }
-								{ return SUB; }
\*								{ return MUL; }
\/								{ return DIV; }
([a-zA-Z][a-zA-Z0-9]*)			{ yylval = Node::Id(yytext); return ID; }
(0|[1-9][0-9]*)					{ yylval = Node::Num(yytext); return NUM; }
\"([^\n\r\"\\]|\\[rnt\"\\])+\" 	{ yylval = Node::Id(yytext); return STRING; }
\/\/[^\r\n]*[ \r|\n|\r\n]?		;
[\t\n\r ]                       ;
.    							{ output::errorLex(yylineno); exit(0); }
%%
