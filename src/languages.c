#include "flint.h"

#define NUM HL_HIGHLIGHT_NUMBERS
#define STR HL_HIGHLIGHT_STRINGS
#define CODE (NUM | STR)
#define BRACES INDENT_BRACES
#define COLON INDENT_COLON

#define LINE(s) .singleline_comment_start = s
#define BLOCK(a, b) .multiline_comment_start = a, .multiline_comment_end = b
#define SLASHES LINE("//"), BLOCK("/*", "*/")
#define HASH LINE("#"), .flags = CODE

struct editorSyntax HLDB[] = {
	/* C family */
	{"c", ".c .h .cpp .cc .cxx .hpp .hh .hxx .ino",
		"switch if while for do break continue return else goto case default sizeof "
		"struct union typedef static enum class const volatile extern inline register "
		"namespace template typename public private protected virtual override new delete "
		"this using try catch throw constexpr operator friend nullptr true false NULL "
		"#include #define #undef #if #ifdef #ifndef #elif #else #endif #pragma",
		"int long double float char unsigned signed void short bool auto size_t ssize_t "
		"int8_t int16_t int32_t int64_t uint8_t uint16_t uint32_t uint64_t FILE",
		SLASHES, .flags = CODE, .indent = BRACES},
	{"c#", ".cs .csx",
		"abstract as async await base break case catch checked class const continue default "
		"delegate do else enum event explicit extern false finally fixed for foreach get goto "
		"if implicit in interface internal is lock namespace new null operator out override "
		"params private protected public readonly record ref return sealed set sizeof static "
		"struct switch this throw true try typeof unchecked unsafe using virtual volatile "
		"where while yield",
		"bool byte char decimal double dynamic float int long object sbyte short string uint "
		"ulong ushort var void",
		SLASHES, .flags = CODE, .indent = BRACES},
	{"objective-c", ".mm",
		"if else for while do switch case default break continue return goto sizeof typedef "
		"struct union enum static const extern self super nil YES NO @interface @implementation "
		"@protocol @property @synthesize @end @selector @autoreleasepool @try @catch #import",
		"int long double float char unsigned signed void short id BOOL NSString NSInteger",
		SLASHES, .flags = CODE, .indent = BRACES},
	{"d", ".d .di",
		"abstract alias assert auto break case cast catch class const continue debug default "
		"delegate do else enum export extern false final finally for foreach function goto if "
		"immutable import in interface invariant is mixin module new nothrow null out override "
		"package private protected public pure return scope shared static struct super switch "
		"synchronized template this throw true try union unittest version while with",
		"bool byte ubyte short ushort int uint long ulong float double real char wchar dchar "
		"void string size_t",
		SLASHES, .flags = CODE, .indent = BRACES},
	{"java", ".java",
		"abstract assert break case catch class const continue default do else enum extends "
		"false final finally for goto if implements import instanceof interface native new "
		"null package private protected public record return static strictfp super switch "
		"synchronized this throw throws transient true try var volatile while yield",
		"boolean byte char double float int long short void String Object Integer",
		SLASHES, .span2s = "\"\"\"", .span2e = "\"\"\"", .flags = CODE, .indent = BRACES},
	{"javascript", ".js .jsx .mjs .cjs",
		"async await break case catch class const continue debugger default delete do else "
		"export extends false finally for from function get if import in instanceof let new "
		"null of return set static super switch this throw true try typeof undefined var void "
		"while with yield",
		"Array Boolean Date Error JSON Map Math Number Object Promise RegExp Set String Symbol",
		SLASHES, .span2s = "`", .span2e = "`", .flags = CODE, .indent = BRACES},
	{"typescript", ".ts .tsx .mts .cts",
		"abstract as async await break case catch class const continue debugger declare default "
		"delete do else enum export extends false finally for from function get if implements "
		"import in infer instanceof interface is keyof let namespace new null of private "
		"protected public readonly return satisfies set static super switch this throw true try "
		"type typeof undefined var void while yield",
		"any bigint boolean never number object string symbol unknown Array Promise Record",
		SLASHES, .span2s = "`", .span2e = "`", .flags = CODE, .indent = BRACES},
	{"go", ".go",
		"break case chan const continue default defer else fallthrough for func go goto if "
		"import interface map package range return select struct switch type var true false "
		"nil iota",
		"any bool byte complex64 complex128 error float32 float64 int int8 int16 int32 int64 "
		"rune string uint uint8 uint16 uint32 uint64 uintptr",
		SLASHES, .span2s = "`", .span2e = "`", .flags = CODE | HL_RAWSPAN, .indent = BRACES},
	{"rust", ".rs",
		"as async await break const continue crate dyn else enum extern false fn for if impl in "
		"let loop match mod move mut pub ref return self Self static struct super trait true "
		"type unsafe use where while",
		"bool char f32 f64 i8 i16 i32 i64 i128 isize str u8 u16 u32 u64 u128 usize String Vec "
		"Option Result Box Some None Ok Err",
		SLASHES, .flags = CODE | HL_CHARQUOTE, .indent = BRACES},
	{"swift", ".swift",
		"actor as associatedtype async await break case catch class continue default defer "
		"deinit do else enum extension fallthrough false fileprivate for func guard if import "
		"in init inout internal is let nil open operator private protocol public repeat rethrows "
		"return self Self static struct subscript super switch throw throws true try typealias "
		"var where while",
		"Any Array Bool Character Dictionary Double Float Int Optional Set String UInt Void",
		SLASHES, .span2s = "\"\"\"", .span2e = "\"\"\"", .flags = CODE, .indent = BRACES},
	{"kotlin", ".kt .kts",
		"abstract actual as break by class companion const constructor continue data do else "
		"enum expect false final for fun if import in init inline interface internal is lateinit "
		"null object open operator override package private protected public return sealed "
		"super suspend this throw true try typealias val var vararg when where while",
		"Any Array Boolean Byte Char Double Float Int List Long Map Short String Unit",
		SLASHES, .span2s = "\"\"\"", .span2e = "\"\"\"", .flags = CODE, .indent = BRACES},
	{"scala", ".scala .sbt",
		"abstract case catch class def do else enum extends false final finally for forSome "
		"given if implicit import lazy match new null object override package private protected "
		"return sealed super then this throw trait true try type using val var while with yield",
		"Any Boolean Byte Char Double Float Int List Long Map Option Short String Unit",
		SLASHES, .span2s = "\"\"\"", .span2e = "\"\"\"", .flags = CODE | HL_CHARQUOTE, .indent = BRACES},
	{"groovy", ".groovy .gradle Jenkinsfile",
		"abstract as assert break case catch class continue def default do else enum extends "
		"false final finally for if implements import in instanceof interface new null package "
		"private protected public return static super switch this throw throws trait true try "
		"while",
		"boolean byte char double float int long short void String",
		SLASHES, .span2s = "\"\"\"", .span2e = "\"\"\"", .flags = CODE, .indent = BRACES},
	{"dart", ".dart",
		"abstract as assert async await break case catch class const continue covariant default "
		"deferred do else enum export extends extension external factory false final finally "
		"for get if implements import in interface is late library mixin new null on operator "
		"part required rethrow return set static super switch this throw true try typedef var "
		"while with yield",
		"bool double dynamic int num void Future List Map Set String Stream",
		SLASHES, .span2s = "\"\"\"", .span2e = "\"\"\"", .flags = CODE, .indent = BRACES},
	{"zig", ".zig .zon",
		"addrspace align allowzero and anyframe asm break catch comptime const continue defer "
		"else enum errdefer error export extern false fn for if inline noalias null opaque or "
		"orelse packed pub resume return struct suspend switch test threadlocal true try "
		"undefined union unreachable usingnamespace var volatile while",
		"anyerror anytype bool comptime_int f16 f32 f64 i8 i16 i32 i64 isize noreturn type u8 "
		"u16 u32 u64 usize void",
		LINE("//"), .flags = CODE, .indent = BRACES},
	{"v", ".vv .vsh",
		"as asm assert atomic break const continue defer else enum false fn for go goto if "
		"import in interface is lock match module mut none or pub return rlock select shared "
		"sizeof spawn static struct true type union unsafe volatile",
		"bool byte f32 f64 i8 i16 int i64 rune string u8 u16 u32 u64 voidptr",
		SLASHES, .flags = CODE, .indent = BRACES},
	{"solidity", ".sol",
		"abstract anonymous assembly break constant constructor continue contract delete do "
		"else emit enum error event external fallback false for function if immutable import "
		"indexed interface internal is library mapping memory modifier new override payable "
		"pragma private public pure receive return returns revert storage struct this true try "
		"unchecked using view virtual while",
		"address bool bytes bytes32 int int256 string uint uint8 uint256",
		SLASHES, .flags = CODE, .indent = BRACES},
	{"apex", ".cls .trigger .apex",
		"abstract break catch class continue delete do else enum extends false final finally "
		"for global if implements insert instanceof interface new null override private "
		"protected public return sharing static super testmethod this throw transient trigger "
		"true try update upsert virtual while with without",
		"blob boolean date datetime decimal double id integer list long map object set sobject "
		"string time void",
		SLASHES, .flags = CODE | HL_NOCASE, .indent = BRACES},
	{"actionscript", ".as",
		"break case catch class const continue default delete do else extends false finally for "
		"function if implements import in interface internal is new null override package "
		"private protected public return static super switch this throw true try var while",
		"Array Boolean int Number Object String uint void",
		SLASHES, .flags = CODE, .indent = BRACES},
	{"haxe", ".hx",
		"abstract break case cast catch class continue default do dynamic else enum extends "
		"extern false final for function if implements import in inline interface macro new "
		"null override package private public return static super switch this throw true try "
		"typedef untyped using var while",
		"Array Bool Dynamic Float Int String Void",
		SLASHES, .flags = CODE, .indent = BRACES},
	{"glsl", ".glsl .vert .frag .geom .comp .tesc .tese",
		"attribute break case const continue default discard do else false flat for if in inout "
		"layout out precision return smooth struct switch true uniform varying while #version "
		"#define #include #ifdef #ifndef #endif",
		"bool int uint float double void vec2 vec3 vec4 ivec2 ivec3 ivec4 mat2 mat3 mat4 "
		"sampler2D samplerCube",
		SLASHES, .flags = CODE, .indent = BRACES},
	{"hlsl", ".hlsl .fx .fxh",
		"break case cbuffer const continue default discard do else false for if in inout out "
		"register return static struct switch tbuffer technique pass true uniform while "
		"#define #include #ifdef #ifndef #endif",
		"bool int uint float half double void float2 float3 float4 float4x4 Texture2D "
		"SamplerState",
		SLASHES, .flags = CODE, .indent = BRACES},
	{"cuda", ".cu .cuh",
		"if else for while do switch case break continue return struct typedef static const "
		"template class namespace #include #define __global__ __device__ __host__ __shared__",
		"int long float double char void bool unsigned size_t dim3",
		SLASHES, .flags = CODE, .indent = BRACES},
	{"verilog", ".v .vh .sv .svh",
		"always always_comb always_ff assign begin case casex casez default else end endcase "
		"endfunction endmodule endtask for function generate if initial inout input module "
		"negedge output parameter localparam posedge repeat task while class endclass interface "
		"endinterface package import",
		"bit byte int integer logic real reg signed time wire unsigned",
		SLASHES, .flags = NUM | STR | HL_CHARQUOTE},
	{"protobuf", ".proto",
		"enum extend extensions import map message oneof option optional package repeated "
		"required reserved returns rpc service stream syntax true false",
		"bool bytes double fixed32 fixed64 float int32 int64 sint32 sint64 string uint32 uint64",
		SLASHES, .flags = CODE, .indent = BRACES},
	{"thrift", ".thrift",
		"const enum exception extends include list map namespace oneway optional required "
		"service set struct throws typedef union",
		"binary bool byte double i16 i32 i64 string void",
		SLASHES, .line2 = "#", .flags = CODE, .indent = BRACES},
	{"graphql", ".graphql .gql",
		"directive enum extend fragment implements input interface mutation on query scalar "
		"schema subscription type union true false null",
		"Boolean Float ID Int String",
		LINE("#"), .span2s = "\"\"\"", .span2e = "\"\"\"", .flags = CODE, .indent = BRACES},

	/* scripting */
	{"python", ".py .pyw .pyi SConstruct",
		"and as assert async await break case class continue def del elif else except finally "
		"for from global if import in is lambda match nonlocal not or pass raise return try "
		"while with yield True False None self",
		"bool bytes dict float frozenset int list object set str tuple type",
		LINE("#"), .span2s = "\"\"\"", .span2e = "\"\"\"",
		.span3s = "'''", .span3e = "'''", .flags = CODE, .indent = BRACES | COLON, .unit = "    "},
	{"cython", ".pyx .pxd .pxi",
		"and as assert break cdef cimport class continue cpdef ctypedef def del elif else "
		"except extern finally for from global if import in is lambda nogil not or pass raise "
		"return try while with yield True False None",
		"bint char double float int long short unsigned void object list dict str",
		LINE("#"), .span2s = "\"\"\"", .span2e = "\"\"\"",
		.span3s = "'''", .span3e = "'''", .flags = CODE, .indent = BRACES | COLON, .unit = "    "},
	{"starlark", ".bzl .bazel .star BUILD WORKSPACE",
		"and break continue def elif else for if in lambda load not or pass return True False "
		"None",
		"dict list str int bool tuple",
		LINE("#"), .span2s = "\"\"\"", .span2e = "\"\"\"", .flags = CODE, .indent = BRACES | COLON, .unit = "    "},
	{"ruby", ".rb .rake .gemspec .ru Rakefile Gemfile Vagrantfile Podfile",
		"BEGIN END alias and begin break case class def defined? do else elsif end ensure false "
		"for if in module next nil not or redo require require_relative rescue retry return "
		"self super then true undef unless until when while yield attr_accessor attr_reader",
		"Array Float Hash Integer Proc Range String Symbol",
		LINE("#"), .span2s = "=begin", .span2e = "=end", .word = "?", .flags = CODE, .indent = BRACES},
	{"crystal", ".cr",
		"abstract alias as begin break case class def do else elsif end ensure enum extend "
		"false for fun if in include lib macro module next nil of out private protected require "
		"rescue return self struct super then true type union unless until when while yield",
		"Array Bool Char Float64 Hash Int32 Int64 String Symbol",
		LINE("#"), .word = "?", .flags = CODE, .indent = BRACES},
	{"php", ".php .phtml .php5",
		"abstract and array as break case catch class clone const continue declare default do "
		"echo else elseif empty enum extends false final finally fn for foreach function global "
		"goto if implements include include_once instanceof interface isset match namespace new "
		"null or print private protected public readonly require require_once return static "
		"switch throw trait true try unset use var while xor yield",
		"bool float int iterable mixed object string void",
		SLASHES, .line2 = "#", .flags = CODE | HL_DOLLAR | HL_NOCASE, .indent = BRACES},
	{"hack", ".hack .hhi",
		"abstract as async await break case catch class const continue do echo else enum "
		"extends final finally for foreach function if implements interface namespace new null "
		"private protected public return static switch throw trait true false try use while",
		"arraykey bool float int mixed num string vec dict keyset void",
		SLASHES, .line2 = "#", .flags = CODE | HL_DOLLAR, .indent = BRACES},
	{"perl", ".pl .pm .t",
		"my our local sub if elsif else unless while until for foreach do last next redo return "
		"use no package require BEGIN END and or not eq ne lt gt le ge cmp print printf die "
		"warn",
		"chomp defined delete each exists grep join keys map push pop shift sort split values",
		LINE("#"), .span2s = "=pod", .span2e = "=cut",
		.flags = CODE | HL_DOLLAR | HL_SPACE_COMMENT, .indent = BRACES},
	{"raku", ".raku .rakumod .p6",
		"my our has sub method class role grammar rule token regex if elsif else unless while "
		"until for loop repeat last next redo return use unit module multi proto given when "
		"gather take say",
		"Int Str Num Rat Bool Array Hash",
		LINE("#"), .flags = CODE | HL_DOLLAR | HL_SPACE_COMMENT, .indent = BRACES},
	{"lua", ".lua .rockspec",
		"and break do else elseif end false for function goto if in local nil not or repeat "
		"return then true until while",
		"assert error ipairs pairs pcall print require select setmetatable string table "
		"tonumber tostring type",
		LINE("--"), BLOCK("--[[", "]]"), .span2s = "[[", .span2e = "]]", .flags = CODE | HL_RAWSPAN, .indent = BRACES},
	{"r", ".r .rmd .rprofile",
		"if else for while repeat function return next break in TRUE FALSE NULL NA Inf NaN "
		"library require source",
		"c list vector matrix data.frame factor character numeric integer logical",
		.word = ".", HASH, .indent = BRACES},
	{"julia", ".jl",
		"abstract baremodule begin break catch const continue do else elseif end export false "
		"finally for function global if import let local macro module mutable nothing primitive "
		"quote return struct true try type using where while",
		"Any Array Bool Char Dict Float32 Float64 Int Int32 Int64 String Symbol Tuple Vector",
		LINE("#"), BLOCK("#=", "=#"), .span2s = "\"\"\"", .span2e = "\"\"\"",
		.flags = CODE | HL_CHARQUOTE, .indent = BRACES},
	{"matlab", ".m",
		"break case catch classdef continue else elseif end enumeration events for function "
		"global if methods otherwise parfor persistent properties return spmd switch try while "
		"true false",
		"double single int8 int16 int32 int64 uint8 logical char cell struct zeros ones",
		LINE("%"), BLOCK("%{", "%}"), .flags = CODE | HL_TRANSPOSE},
	{"shell", ".sh .bash .zsh .ksh .bashrc .zshrc .profile .bash_profile PKGBUILD APKBUILD",
		"if then elif else fi case esac for select while until do done in function return "
		"break continue exit local export readonly declare unset shift source alias eval exec "
		"set trap",
		"cd echo printf read test mkdir rm cp mv cat grep sed awk find",
		LINE("#"), .flags = CODE | HL_DOLLAR | HL_SPACE_COMMENT, .indent = BRACES},
	{"fish", ".fish",
		"and begin break builtin case command continue else end exit for function if in not or "
		"return set source switch while",
		"abbr argparse cd echo math read string test",
		LINE("#"), .flags = CODE | HL_DOLLAR | HL_SPACE_COMMENT, .indent = BRACES},
	{"nushell", ".nu",
		"alias break const continue def else export extern for if let loop match module mut "
		"overlay return source try use while true false null",
		"bool date filesize float int list record string table",
		LINE("#"), .flags = CODE | HL_DOLLAR, .indent = BRACES},
	{"powershell", ".ps1 .psm1 .psd1",
		"begin break catch class continue data do dynamicparam else elseif end enum exit filter "
		"finally for foreach from function if in param process return switch throw trap try "
		"until using while",
		"string int long bool double array hashtable switch",
		LINE("#"), BLOCK("<#", "#>"), .word = "-",
		.flags = CODE | HL_DOLLAR | HL_NOCASE | HL_NOESCAPE, .indent = BRACES},
	{"batch", ".bat .cmd",
		"call cd choice cls copy del do echo else endlocal errorlevel exist exit for goto if in "
		"md mkdir move not pause popd pushd rd ren rmdir set setlocal shift start type",
		"on off nul defined equ neq lss leq gtr geq",
		LINE("rem "), .line2 = "::",
		.flags = CODE | HL_NOCASE | HL_NOESCAPE | HL_BOL_COMMENT},
	{"tcl", ".tcl .tk",
		"after append array break catch continue else elseif error eval expr for foreach global "
		"if incr lappend lindex list llength namespace proc puts return set source string "
		"switch unset uplevel upvar variable while",
		"dict file info regexp regsub",
		LINE("#"), .flags = NUM | STR | HL_DOLLAR | HL_BOL_COMMENT, .indent = BRACES},
	{"awk", ".awk",
		"BEGIN END break continue delete do else exit for function if in next nextfile print "
		"printf return while getline",
		"gsub index length match split sprintf sub substr tolower toupper NF NR FS OFS",
		LINE("#"), .flags = CODE | HL_DOLLAR, .indent = BRACES},
	{"autohotkey", ".ahk",
		"break case class continue else for global if loop return static switch throw try "
		"until while local",
		"Send Click MsgBox Run Sleep WinActivate",
		LINE(";"), BLOCK("/*", "*/"), .flags = CODE | HL_NOCASE | HL_NOESCAPE, .indent = BRACES},
	{"applescript", ".applescript .scpt",
		"and as considering else end error exit from global if ignoring in is local my not of "
		"on or property repeat return set tell then to try use using while with",
		"application boolean integer list real record text",
		LINE("--"), BLOCK("(*", "*)"), .flags = CODE | HL_NOCASE},
	{"gdscript", ".gd",
		"and as assert await break class class_name const continue elif else enum extends for "
		"func if in is match not or pass return self signal static super var void while true "
		"false null @export @onready",
		"bool int float String Array Dictionary Node Vector2 Vector3",
		HASH, .indent = BRACES | COLON},
	{"coffeescript", ".coffee",
		"and break by catch class continue delete do else extends false finally for if in is "
		"isnt new no not null of off on or return super switch then this throw true try typeof "
		"undefined unless until when while yes",
		"Array Boolean Number Object String",
		LINE("#"), BLOCK("###", "###"), .flags = CODE},
	{"qml", ".qml",
		"import property signal function var let const if else for while return true false "
		"null readonly required alias on",
		"bool color int real string url Item Rectangle Text",
		SLASHES, .flags = CODE, .indent = BRACES},

	/* functional and lisp */
	{"haskell", ".hs .lhs",
		"case class data default deriving do else forall foreign if import in infix infixl "
		"infixr instance let module newtype of qualified then type where",
		"Bool Char Double Either Float IO Int Integer Maybe String Just Nothing True False",
		LINE("--"), BLOCK("{-", "-}"), .word = "'", .flags = CODE | HL_CHARQUOTE},
	{"purescript", ".purs",
		"ado case class data derive do else false forall foreign if import in infix instance "
		"let module newtype of then true type where",
		"Array Boolean Char Effect Int Maybe Number String Unit",
		LINE("--"), BLOCK("{-", "-}"), .word = "'", .flags = CODE | HL_CHARQUOTE},
	{"elm", ".elm",
		"alias as case else exposing if import in let module of port then type",
		"Bool Char Float Int List Maybe String True False",
		LINE("--"), BLOCK("{-", "-}"), .flags = CODE | HL_CHARQUOTE},
	{"ocaml", ".ml .mli .mll .mly",
		"and as assert begin class constraint do done downto else end exception external false "
		"for fun function functor if in include inherit initializer lazy let match method "
		"module mutable new nonrec object of open or private rec sig struct then to true try "
		"type val virtual when while with",
		"array bool char float int list option string unit",
		BLOCK("(*", "*)"), .word = "'", .flags = CODE | HL_CHARQUOTE},
	{"f#", ".fs .fsi .fsx",
		"abstract and as assert base begin class default delegate do done downcast downto elif "
		"else end exception extern false finally for fun function global if in inherit inline "
		"interface internal lazy let match member module mutable namespace new null of open or "
		"override private public rec return static struct then to true try type upcast use val "
		"void when while with yield",
		"bool byte char decimal float int int64 list option seq string unit",
		LINE("//"), BLOCK("(*", "*)"), .span2s = "\"\"\"", .span2e = "\"\"\"",
		.flags = CODE | HL_CHARQUOTE},
	{"standard ml", ".sml .sig",
		"abstype and andalso as case datatype do else end exception fn fun handle if in infix "
		"let local nonfix of op open orelse raise rec then type val while with",
		"bool char int list option real string unit",
		BLOCK("(*", "*)"), .flags = CODE},
	{"reason", ".re .rei",
		"and as assert else external false for fun if in include let module mutable nonrec of "
		"open rec switch to true try type when while",
		"array bool float int list option string unit",
		SLASHES, .flags = CODE | HL_CHARQUOTE, .indent = BRACES},
	{"rescript", ".res .resi",
		"and as assert else exception external false for if in include let module mutable of "
		"open rec switch to true try type when while async await",
		"array bool float int list option string unit",
		SLASHES, .span2s = "`", .span2e = "`", .flags = CODE | HL_CHARQUOTE, .indent = BRACES},
	{"idris", ".idr",
		"case data do else if import in interface implementation let module of record then "
		"total where with public export",
		"Bool Char Double Int Integer List Maybe Nat String Type Vect",
		LINE("--"), BLOCK("{-", "-}"), .flags = CODE | HL_CHARQUOTE},
	{"lean", ".lean",
		"by calc def do else end example export have if import in inductive instance let match "
		"namespace open section show structure then theorem lemma variable where with fun",
		"Bool Int List Nat Option Prop String Type",
		LINE("--"), BLOCK("/-", "-/"), .flags = CODE | HL_CHARQUOTE},
	{"erlang", ".erl .hrl",
		"after and andalso band begin bnot bor bsl bsr bxor case catch cond div end fun if let "
		"maybe not of or orelse receive rem try when xor -module -export -include -define "
		"-record",
		"atom binary boolean float integer list map pid tuple true false ok error",
		LINE("%"), .flags = CODE},
	{"elixir", ".ex .exs",
		"after alias and case catch cond def defp defmodule defmacro defstruct defprotocol "
		"defimpl do else end false fn for if import in nil not or quote raise receive require "
		"rescue true try unless unquote use when with",
		"Enum Kernel List Map String Agent GenServer Process",
		LINE("#"), .span2s = "\"\"\"", .span2e = "\"\"\"", .word = "?", .flags = CODE},
	{"gleam", ".gleam",
		"as assert auto case const echo else fn if implement import let macro opaque panic pub "
		"test todo type use",
		"Bool Float Int List Nil Result String Ok Error True False",
		LINE("//"), .flags = CODE},
	{"clojure", ".clj .cljs .cljc .edn",
		"case catch cond def defmacro defn defn- defprotocol defrecord do doseq dotimes finally "
		"fn for if if-let let letfn loop new ns quote recur require throw try var when when-let "
		"nil true false",
		"apply assoc conj cons count filter first get map merge reduce rest str update vec",
		LINE(";"), .word = "-?!*", .quotes = "\"", .flags = CODE},
	{"common lisp", ".lisp .lsp .cl .asd",
		"and case cond defclass defconstant defgeneric defmacro defmethod defpackage "
		"defparameter defstruct defun defvar do dolist dotimes flet if in-package labels lambda "
		"let let* loop not or progn quote return setf setq unless when nil t",
		"apply car cdr cons format funcall list mapcar",
		LINE(";"), BLOCK("#|", "|#"), .word = "-*?!", .quotes = "\"", .flags = CODE},
	{"scheme", ".scm .ss .sld",
		"and begin case cond define define-syntax delay do else if lambda let let* letrec or "
		"quote set! syntax-rules unless when",
		"apply car cdr cons display list map vector",
		LINE(";"), BLOCK("#|", "|#"), .word = "-*?!", .quotes = "\"", .flags = CODE},
	{"racket", ".rkt",
		"and begin case cond define define-syntax define-values for for/list if lambda let let* "
		"letrec match module provide require set! struct unless when",
		"apply car cdr cons displayln list map vector hash",
		LINE(";"), BLOCK("#|", "|#"), .word = "-*?!/", .quotes = "\"", .flags = CODE},
	{"emacs lisp", ".el .emacs",
		"and cond condition-case defconst defcustom defmacro defun defvar if interactive lambda "
		"let let* or progn provide require save-excursion setq unless when while nil t",
		"car cdr cons list mapcar message format",
		LINE(";"), .word = "-*?!", .quotes = "\"", .flags = CODE},

	/* classic and systems */
	{"fortran", ".f .for .f90 .f95 .f03 .f08",
		"allocate call case contains continue cycle deallocate do else elseif end enddo endif "
		"exit function goto if implicit intent interface module none print program read return "
		"select stop subroutine then type use where while write",
		"character complex double integer logical precision real",
		LINE("!"), .flags = CODE | HL_NOCASE | HL_NOESCAPE},
	{"cobol", ".cob .cbl .cpy",
		"accept add call close compute data display divide division else end-if evaluate exit "
		"identification if move multiply open perform procedure program-id read section stop "
		"subtract until using when working-storage write",
		"pic picture value occurs redefines comp",
		LINE("*>"), .word = "-", .flags = CODE | HL_NOCASE | HL_NOESCAPE},
	{"pascal", ".pas .dpr .lpr",
		"and array begin case class const constructor destructor div do downto else end except "
		"exit file finally for function goto if implementation in inherited interface label mod "
		"nil not object of or packed private procedure program property protected public raise "
		"record repeat set shl shr then to try type unit until uses var while with xor",
		"boolean byte cardinal char double integer longint real shortint single string word",
		LINE("//"), BLOCK("{", "}"), .span2s = "(*", .span2e = "*)",
		.flags = CODE | HL_NOCASE | HL_NOESCAPE},
	{"ada", ".adb .ads .ada",
		"abort abs abstract accept access aliased all and array at begin body case constant "
		"declare delay delta digits do else elsif end entry exception exit for function generic "
		"goto if in interface is limited loop mod new not null of or others out overriding "
		"package pragma private procedure protected raise range record rem renames return "
		"reverse select separate subtype tagged task terminate then type until use when while "
		"with xor",
		"boolean character duration float integer natural positive string",
		LINE("--"), .flags = CODE | HL_NOCASE | HL_NOESCAPE | HL_CHARQUOTE},
	{"visual basic", ".vb .vbs .bas .frm",
		"and as byref byval call case catch class const dim do each else elseif end enum exit "
		"false finally for friend function get if implements imports in inherits interface is "
		"loop me mod module namespace new next not nothing of on option or private property "
		"public redim return select set shared static step sub then throw to true try until "
		"wend while with",
		"boolean byte date decimal double integer long object short single string variant",
		LINE("'"), .quotes = "\"", .flags = CODE | HL_NOCASE | HL_NOESCAPE},
	{"assembly", ".asm .s .nasm",
		"mov movl movq lea push pop call ret jmp je jne jz jnz jg jge jl jle cmp test add sub "
		"mul imul div idiv inc dec and or xor not shl shr int syscall nop ldr str bl bx section "
		"global extern db dw dd dq resb equ .text .data .bss .globl .section",
		"rax rbx rcx rdx rsi rdi rbp rsp eax ebx ecx edx esi edi ebp esp al ah bl r8 r9 r10 r11 "
		"r12 r13 r14 r15 byte word dword qword",
		LINE(";"), BLOCK("/*", "*/"), .line2 = "//", .flags = CODE | HL_NOCASE},
	{"llvm", ".ll",
		"add alloca and br call declare define getelementptr global icmp load mul phi ret sdiv "
		"select store sub switch xor",
		"i1 i8 i16 i32 i64 float double void ptr label",
		LINE(";"), .flags = CODE},
	{"webassembly", ".wat .wast",
		"module func param result local global memory data export import call if else end loop "
		"block br br_if return type table elem",
		"i32 i64 f32 f64 funcref externref",
		LINE(";;"), BLOCK("(;", ";)"), .flags = CODE},
	{"vhdl", ".vhd .vhdl",
		"all and architecture array begin case component constant downto else elsif end entity "
		"for function generate generic if in inout is library loop map nand nor not of or "
		"others out port process signal subtype then to type use variable wait when while with "
		"xor",
		"bit boolean integer natural std_logic std_logic_vector signed unsigned",
		LINE("--"), BLOCK("/*", "*/"), .flags = CODE | HL_NOCASE | HL_CHARQUOTE},
	{"smalltalk", ".st",
		"self super nil true false thisContext ifTrue ifFalse whileTrue do new",
		"Array Dictionary Integer Object OrderedCollection String Transcript",
		BLOCK("\"", "\""), .quotes = "'", .flags = CODE},
	{"prolog", ".pro .prolog",
		"is mod not true false fail halt dynamic module use_module findall assert retract",
		"append atom format length member nl write writeln",
		LINE("%"), BLOCK("/*", "*/"), .flags = CODE},
	{"forth", ".fth .4th .forth",
		"if else then do loop begin until while repeat variable constant create does",
		"dup drop swap over rot emit cr",
		LINE("\\ "), .flags = NUM},
	{"nim", ".nim .nims .nimble",
		"and as asm bind block break case cast concept const continue converter defer discard "
		"distinct div do elif else end enum except export finally for from func if import in "
		"include interface is isnot iterator let macro method mixin mod nil not notin object of "
		"or out proc ptr raise ref return shl shr static template try tuple type using var when "
		"while xor yield true false",
		"bool char float int int8 int16 int32 int64 seq string uint",
		LINE("#"), BLOCK("#[", "]#"), .span2s = "\"\"\"", .span2e = "\"\"\"",
		.flags = CODE | HL_RAWSPAN | HL_CHARQUOTE, .indent = COLON, .unit = "    "},

	/* data science and query */
	{"sql", ".sql .ddl .dml .psql",
		"add all alter and as asc begin between by case check column commit constraint create "
		"cross database default delete desc distinct drop else end exists foreign from full "
		"function group having if in index inner insert into is join key left like limit not "
		"null offset on or order outer primary procedure references returning right rollback "
		"select set table then transaction trigger union unique update values view when where "
		"with",
		"bigint blob boolean char date datetime decimal float int integer json numeric real "
		"serial smallint text time timestamp uuid varchar",
		LINE("--"), BLOCK("/*", "*/"), .flags = CODE | HL_NOCASE | HL_NOESCAPE},
	{"cypher", ".cypher .cql",
		"match optional where return create merge delete detach set remove with unwind order by "
		"skip limit union as and or not in is null true false",
		"count collect sum avg min max",
		SLASHES, .flags = CODE | HL_NOCASE},
	{"sas", ".sas",
		"data set run proc quit if then else do end by where keep drop rename merge input "
		"datalines libname macro mend let",
		"print sort means freq sql reg",
		BLOCK("/*", "*/"), .flags = CODE | HL_NOCASE},
	{"stata", ".do .ado",
		"use generate replace drop keep sort merge if in foreach forvalues while else local "
		"global program end summarize regress tabulate",
		"byte int long float double str",
		SLASHES, .flags = CODE},

	/* web and markup */
	{"html", ".html .htm .xhtml", "DOCTYPE", NULL,
		BLOCK("<!--", "-->"), .flags = STR | HL_MARKUP},
	{"xml", ".xml .xsd .xsl .xslt .svg .plist .csproj .vcxproj .xaml", "DOCTYPE", NULL,
		BLOCK("<!--", "-->"), .flags = STR | HL_MARKUP},
	{"vue", ".vue", "template script style", NULL,
		BLOCK("<!--", "-->"), .flags = STR | HL_MARKUP},
	{"svelte", ".svelte", "script style", NULL,
		BLOCK("<!--", "-->"), .flags = STR | HL_MARKUP},
	{"astro", ".astro", "script style", NULL,
		BLOCK("<!--", "-->"), .flags = STR | HL_MARKUP},
	{"css", ".css",
		"@charset @font-face @import @keyframes @media @supports important",
		"align-items background border bottom color display flex font font-family font-size "
		"font-weight grid height justify-content left margin max-width min-width opacity "
		"overflow padding position right text-align top transform transition width z-index",
		BLOCK("/*", "*/"), .word = "-", .flags = CODE, .indent = BRACES},
	{"scss", ".scss .sass",
		"@charset @each @else @extend @for @forward @function @if @import @include @media @mixin "
		"@return @use @while important",
		"align-items background border color display flex font font-size height margin padding "
		"position width",
		SLASHES, .word = "-", .flags = CODE | HL_DOLLAR, .indent = BRACES},
	{"less", ".less",
		"@import @media @keyframes when important",
		"align-items background border color display flex font font-size height margin padding "
		"position width",
		SLASHES, .word = "-", .flags = CODE, .indent = BRACES},
	{"stylus", ".styl",
		"if else for in return unless @import @media @keyframes",
		"background border color display font height margin padding position width",
		SLASHES, .word = "-", .flags = CODE},
	{"markdown", ".md .markdown .mdx", NULL, NULL,
		BLOCK("<!--", "-->"), .span2s = "```", .span2e = "```",
		.quotes = "`", .flags = STR | HL_HEADINGS | HL_NOESCAPE},
	{"restructuredtext", ".rst", NULL, NULL,
		LINE(".. "), .quotes = "`", .flags = STR | HL_BOL_COMMENT},
	{"asciidoc", ".adoc .asciidoc", NULL, NULL,
		LINE("//"), .quotes = "`", .flags = STR | HL_BOL_COMMENT},
	{"org", ".org", "TODO DONE", NULL,
		LINE("# "), .quotes = "\"", .flags = STR | HL_BOL_COMMENT},
	{"latex", ".tex .sty .ltx", NULL, NULL,
		LINE("%"), .flags = NUM | HL_COMMANDS},
	{"bibtex", ".bib",
		"@article @book @inproceedings @misc @phdthesis @techreport @online", NULL,
		LINE("%"), .quotes = "\"", .flags = CODE},
	{"typst", ".typ",
		"#let #set #show #import #include #if #for #while", NULL,
		SLASHES, .quotes = "\"", .flags = CODE},
	{"pug", ".pug .jade",
		"doctype html head body div if else each while case when include extends block mixin",
		NULL, LINE("//"), .flags = CODE},
	{"haml", ".haml", "if else each do end unless", NULL,
		LINE("-#"), .flags = CODE},
	{"erb", ".erb .ejs",
		"if else elsif end unless each do for in while return", NULL,
		BLOCK("<!--", "-->"), .flags = CODE | HL_MARKUP},
	{"handlebars", ".hbs .handlebars .mustache", "if else unless each with", NULL,
		BLOCK("<!--", "-->"), .span2s = "{{!", .span2e = "}}", .flags = STR | HL_MARKUP},
	{"jinja", ".j2 .jinja .jinja2 .twig .liquid",
		"block endblock extends include for endfor if elif else endif macro endmacro set in "
		"not and or",
		NULL, BLOCK("{#", "#}"), .span2s = "<!--", .span2e = "-->", .flags = CODE},

	/* config, build and devops */
	{"json", ".json .jsonl .geojson .webmanifest composer.lock", "true false null", NULL,
		.quotes = "\"", .flags = CODE | HL_KEYS, .indent = BRACES},
	{"jsonc", ".jsonc .json5", "true false null", NULL,
		SLASHES, .flags = CODE | HL_KEYS, .indent = BRACES},
	{"yaml", ".yml .yaml .clang-format", "true false null yes no on off", NULL,
		LINE("#"), .flags = CODE | HL_KEYS | HL_SPACE_COMMENT, .indent = COLON, .unit = "  "},
	{"toml", ".toml Pipfile", "true false", NULL,
		LINE("#"), .span2s = "\"\"\"", .span2e = "\"\"\"",
		.flags = CODE | HL_KEYS | HL_SECTIONS},
	{"ini", ".ini .cfg .conf .editorconfig .gitconfig .properties .service .desktop",
		"true false yes no on off", NULL,
		LINE("#"), .line2 = ";",
		.flags = CODE | HL_KEYS | HL_SECTIONS | HL_BOL_COMMENT},
	{"dotenv", ".env .envrc", "export true false", NULL,
		LINE("#"), .flags = CODE | HL_KEYS | HL_DOLLAR | HL_SPACE_COMMENT},
	{"makefile", "Makefile makefile GNUmakefile .mk .mak",
		"ifeq ifneq ifdef ifndef else endif include define endef export override .PHONY", NULL,
		LINE("#"), .flags = STR | HL_KEYS | HL_DOLLAR},
	{"cmake", "CMakeLists.txt .cmake",
		"add_executable add_library add_subdirectory cmake_minimum_required else elseif "
		"endforeach endfunction endif endmacro endwhile find_package foreach function if "
		"include install macro message option project set target_include_directories "
		"target_link_libraries while",
		"PUBLIC PRIVATE INTERFACE REQUIRED STATIC SHARED ON OFF",
		LINE("#"), .flags = CODE | HL_DOLLAR | HL_NOCASE, .indent = BRACES},
	{"meson", "meson.build meson_options.txt",
		"if elif else endif foreach endforeach and or not true false",
		"project executable library dependency subdir", HASH},
	{"ninja", ".ninja", "rule build default include subninja pool", NULL,
		LINE("#"), .flags = NUM | HL_DOLLAR},
	{"dockerfile", "Dockerfile Containerfile .dockerfile",
		"FROM RUN CMD LABEL EXPOSE ENV ADD COPY ENTRYPOINT VOLUME USER WORKDIR ARG ONBUILD "
		"STOPSIGNAL HEALTHCHECK SHELL AS", NULL,
		LINE("#"), .flags = CODE | HL_DOLLAR | HL_BOL_COMMENT},
	{"terraform", ".tf .tfvars .hcl",
		"data locals module output provider resource terraform variable for in if dynamic true "
		"false null",
		"string number bool list map set object",
		SLASHES, .line2 = "#", .word = "-", .flags = CODE | HL_KEYS, .indent = BRACES},
	{"nix", ".nix",
		"assert else if import in inherit let or rec then with true false null", NULL,
		LINE("#"), BLOCK("/*", "*/"), .span2s = "''", .span2e = "''",
		.quotes = "\"", .word = "-'", .flags = CODE, .indent = BRACES},
	{"puppet", ".pp",
		"and case class default define elsif else false if in inherits node or true undef "
		"unless", "file package service exec user group",
		LINE("#"), BLOCK("/*", "*/"), .flags = CODE | HL_DOLLAR, .indent = BRACES},
	{"nginx", "nginx.conf .nginx",
		"server location listen server_name root index proxy_pass upstream include return "
		"rewrite if set http events", "on off",
		LINE("#"), .flags = CODE | HL_DOLLAR | HL_SPACE_COMMENT, .indent = BRACES},
	{"apache", ".htaccess httpd.conf apache2.conf",
		"ServerName ServerRoot DocumentRoot Listen Directory VirtualHost RewriteEngine "
		"RewriteRule RewriteCond Require Options AllowOverride", "On Off",
		LINE("#"), .flags = CODE | HL_BOL_COMMENT},
	{"vimscript", ".vim .vimrc",
		"augroup autocmd call catch command echo else elseif endfor endfunction endif endtry "
		"endwhile execute finally for function if let map nnoremap noremap return set syntax "
		"try while", NULL,
		LINE("\""), .flags = CODE | HL_BOL_COMMENT},
	{"ignore", ".gitignore .dockerignore .npmignore", NULL, NULL,
		LINE("#"), .flags = HL_BOL_COMMENT},
	{"diff", ".diff .patch", NULL, NULL, .flags = HL_DIFF},
};

const unsigned int HLDB_ENTRIES = sizeof(HLDB) / sizeof(HLDB[0]);
