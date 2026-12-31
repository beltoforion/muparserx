/** \file
	\brief Implementation of the unit test for muParserX.

	<pre>
				  __________                                 ____  ___
	  _____  __  _\______   \_____ _______  ______ __________\   \/  /
	 /     \|  |  \     ___/\__  \\_  __ \/  ___// __ \_  __ \     /
	|  Y Y  \  |  /    |     / __ \|  | \/\___ \\  ___/|  | \/     \
	|__|_|  /____/|____|    (____  /__|  /____  >\___  >__| /___/\  \
		  \/                     \/           \/     \/           \_/
	Copyright (C) 2026 Ingo Berg
	All rights reserved.

	Redistribution and use in source and binary forms, with or without
	modification, are permitted provided that the following conditions are met:

	* Redistributions of source code must retain the above copyright notice,
	this list of conditions and the following disclaimer.
	* Redistributions in binary form must reproduce the above copyright notice,
	this list of conditions and the following disclaimer in the documentation
	and/or other materials provided with the distribution.

	THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
	ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
	WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
	IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
	INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
	NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
	PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
	WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
	ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
	POSSIBILITY OF SUCH DAMAGE.
	</pre>
	*/
#include "Test.h"
#include "muparserx/Value.h"

#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <iostream>
#include <complex>
#include <limits>

#define MUP_CONST_PI  3.141592653589793238462643
#define MUP_CONST_E   2.718281828459045235360287

using namespace std;

MUP_NAMESPACE_START

//-----------------------------------------------------------------------------------------------
//
// class OprtStrAdd
//
//-----------------------------------------------------------------------------------------------

class DbgSillyAdd : public IOprtBin
{
public:

	DbgSillyAdd()
		:IOprtBin(_T("++"), (int)prADD_SUB, oaLEFT)
	{}


	void Eval(ptr_val_type *stack, [[maybe_unused]] int argc, int /*nret*/)
	{
		assert(argc == 2);
		float_type a = stack[0]->GetFloat();
		float_type b = stack[1]->GetFloat();
		Return(stack, 0, a + b);
	}


	const char_type* GetDesc() const
	{
		return _T("internally used operator without special meaning for unit testing");
	}


	IToken* Clone() const
	{
		return new DbgSillyAdd(*this);
	}
};


class FunTest0 : public ICallback
{
public:
	FunTest0() : ICallback(cmFUNC, _T("test0"), 0)
	{}

	virtual void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/)
	{
		Return(stack, 0, 0.0);
	}

	virtual const char_type* GetDesc() const
	{
		return _T("");
	}

	virtual IToken* Clone() const
	{
		return new FunTest0(*this);
	}
}; // class FunTest0


class FunReturnFalse : public ICallback
{
public:
	FunReturnFalse() : ICallback(cmFUNC, _T("returnFalse"), 0)
	{}

	virtual void Eval(ptr_val_type *stack, int /*a_iArgc*/, int /*nret*/)
	{
		Return(stack, 0, false);
	}

	virtual const char_type* GetDesc() const
	{
		return _T("");
	}

	virtual IToken* Clone() const
	{
		return new FunReturnFalse(*this);
	}
}; // class FunTest0



/** \brief Returns more values than it has arguments. */
class FunTestMultiRet : public ICallback
{
public:
	FunTestMultiRet() : ICallback(cmFUNC, _T("multiret"), 1, 4)
	{}

	virtual void Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
	{
		float_type v = stack[0]->GetFloat();
		for (int i = 0; i < GetRetc(); ++i)
			Return(stack, i, v + i);
	}

	virtual const char_type* GetDesc() const
	{
		return _T("");
	}

	virtual IToken* Clone() const
	{
		return new FunTestMultiRet(*this);
	}
}; // class FunTestMultiRet


/** \brief The return value refers to the content of the stack position it is written to. */
class FunTestFirst : public ICallback
{
public:
	FunTestFirst() : ICallback(cmFUNC, _T("first"), 1)
	{}

	virtual void Eval(ptr_val_type *stack, int /*argc*/, int /*nret*/)
	{
		Return(stack, 0, stack[0]->At(0, 0));
	}

	virtual const char_type* GetDesc() const
	{
		return _T("");
	}

	virtual IToken* Clone() const
	{
		return new FunTestFirst(*this);
	}
}; // class FunTestFirst


int ParserTester::c_iCount = 0;



ParserTester::ParserTester()
	:m_vTestFun()
	, m_stream(&console())
{
	AddTest(&ParserTester::TestParserValue);
	AddTest(&ParserTester::TestUndefVar);
	AddTest(&ParserTester::TestErrorCodes);
	AddTest(&ParserTester::TestEqn);
	AddTest(&ParserTester::TestIfElse);
	AddTest(&ParserTester::TestStringFun);
	AddTest(&ParserTester::TestMatrix);
	AddTest(&ParserTester::TestComplex);
	AddTest(&ParserTester::TestVector);
	AddTest(&ParserTester::TestBinOp);
	AddTest(&ParserTester::TestPostfix);
	AddTest(&ParserTester::TestInfix);
	AddTest(&ParserTester::TestMultiArg);
	AddTest(&ParserTester::TestMatrixSyntax);
	AddTest(&ParserTester::TestMultiAssign);
	AddTest(&ParserTester::TestRange);
	AddTest(&ParserTester::TestElementwise);
	AddTest(&ParserTester::TestVectorFun);
	AddTest(&ParserTester::TestLogic);
	AddTest(&ParserTester::TestLinAlg);
	AddTest(&ParserTester::TestMatrixStorage);
	AddTest(&ParserTester::TestIndexStyle);
	AddTest(&ParserTester::TestScript);
	AddTest(&ParserTester::TestValReader);
	AddTest(&ParserTester::TestIssueReports);

	ParserTester::c_iCount = 0;
}

//---------------------------------------------------------------------------
int ParserTester::TestIssueReports()
{
	int iNumErr = 0;
	*m_stream << _T("testing github issue reports...");

	// Github: Issue 55
	iNumErr += ThrowTest(_T("[0,[0]]*[0,[0]]*[,[0]]*[0,[0]0,[0]]*[0,[0]]*[,[0]]*[0]*[000]"), ecUNEXPECTED_COMMA);

	// Github: Issue 56
	iNumErr += ThrowTest(_T("0M(,1)(0/1M(0M)M)"), ecUNEXPECTED_PARENS);

	// Github Issue 57:
	iNumErr += ThrowTest(_T("[?[[[[:44"), ecUNEXPECTED_CONDITIONAL);

	// Github Issue 60
	iNumErr += ThrowTest(_T("0<01?1=:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("0<01?1<:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("0<01?1>:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("0<01?1-:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("0<01?1-:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("0<01?1-:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("0<01?1-:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("0<01?1-:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("0<01?1+:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("0<01?1*:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("0<01?1/:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("0<01?1&:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("0<01?1<<:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("0<01?1>>:1"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("[ ? 0 : 7m]-[7, -00007m]-[7M]"), ecUNEXPECTED_CONDITIONAL);
	iNumErr += ThrowTest(_T("[ [ [ ? 2 ], 7:2 ]*7m ]"), ecUNEXPECTED_CONDITIONAL);

	// Not too happy about the undefined code, but better than a crash of an assertion at runtime
	iNumErr += ThrowTest(_T("[0<0?0,0:0<0]"), ecUNEXPECTED_COMMA);

	// Github Issue 63
	iNumErr += ThrowTest(_T("0<0-0--eye()"), ecINVALID_NUMBER_OF_PARAMETERS);

	// Github Issue 115
	iNumErr += EqnTest(_T("organisation==\"ACME\""), true, true);

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestUndefVar()
{
	int iNumErr = 0;
	*m_stream << _T("testing implicit definition of undefined variables...");

	// Test 1: No variables defined, test detection of undefined variables
	{
		ParserX p;
		p.SetExpr(_T("a+b+c+d"));
		const mup::var_maptype &expr_var = p.GetExprVar();
		const mup::var_maptype &var = p.GetVar();

		// The expression contains 4 undefined variables
		if (expr_var.size() != 4)
			iNumErr++;

		// There are no variables defined
		if (var.size() != 0)
			iNumErr++;
	}

	// Test 2: Variables were defined explicitely, test detection of variables
	{
		ParserX p;

		// Now define the variables and perform the check again
		Value vVarVal[] = { 1.0, 2.0, 3.0, 4.0 };
		p.DefineVar(_T("a"), Variable(&vVarVal[0]));
		p.DefineVar(_T("b"), Variable(&vVarVal[1]));
		p.DefineVar(_T("c"), Variable(&vVarVal[2]));
		p.DefineVar(_T("d"), Variable(&vVarVal[3]));

		p.SetExpr(_T("a+b+c+d"));
		const mup::var_maptype &expr_var = p.GetExprVar();
		const mup::var_maptype &var = p.GetVar();

		// The expression contains 4 undefined variables
		if (expr_var.size() != 4)
			iNumErr++;

		// There are no variables defined
		if (var.size() != 4)
			iNumErr++;
	}

	// Test 3: Variables were defined implicitels, test detection of undefined variables
	{
		ParserX p;

		// Now define the variables and perform the check again
		p.EnableAutoCreateVar(true);

		p.SetExpr(_T("a+b+c+d"));
		const mup::var_maptype &expr_var = p.GetExprVar();
		const mup::var_maptype &var = p.GetVar();

		// The expression contains 4 undefined variables
		if (expr_var.size() != 4)
			iNumErr++;

		// There are no variables defined
		if (var.size() != 4)
			iNumErr++;
	}

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestMatrix()
{
	int iNumErr = 0;
	*m_stream << _T("testing matrix calculations...");
	m_bMatlabIndex = true;

	Value unity(3, 3, 0);
	unity.At(0, 0) = 1.0;
	unity.At(1, 1) = 1.0;
	unity.At(2, 2) = 1.0;

	Value va(3, 0);
	va.At(0) = 1.0;
	va.At(1) = 2.0;
	va.At(2) = 3.0;

	//Value m2(3, 3, 0);
	//m2.At(0, 0) = 1;  m2.At(0, 1) = 2;  m2.At(0, 2) = 3;
	//m2.At(1, 0) = 4;  m2.At(1, 1) = 5;  m2.At(1, 2) = 6;
	//m2.At(2, 0) = 7;  m2.At(2, 1) = 8;  m2.At(2, 2) = 9;

	Value m1_plus_m2(3, 3, 0);
	m1_plus_m2.At(0, 0) = 2.0;  m1_plus_m2.At(0, 1) = 2.0;  m1_plus_m2.At(0, 2) = 3.0;
	m1_plus_m2.At(1, 0) = 4.0;  m1_plus_m2.At(1, 1) = 6.0;  m1_plus_m2.At(1, 2) = 6.0;
	m1_plus_m2.At(2, 0) = 7.0;  m1_plus_m2.At(2, 1) = 8.0;  m1_plus_m2.At(2, 2) = 10.0;

	Value m2_minus_m1(3, 3, 0);
	m2_minus_m1.At(0, 0) = 0.0;  m2_minus_m1.At(0, 1) = 2.0;  m2_minus_m1.At(0, 2) = 3.0;
	m2_minus_m1.At(1, 0) = 4.0;  m2_minus_m1.At(1, 1) = 4.0;  m2_minus_m1.At(1, 2) = 6.0;
	m2_minus_m1.At(2, 0) = 7.0;  m2_minus_m1.At(2, 1) = 8.0;  m2_minus_m1.At(2, 2) = 8.0;

	Value m2_times_10(3, 3, 0);
	m2_times_10.At(0, 0) = 10.0;  m2_times_10.At(0, 1) = 20.0;  m2_times_10.At(0, 2) = 30.0;
	m2_times_10.At(1, 0) = 40.0;  m2_times_10.At(1, 1) = 50.0;  m2_times_10.At(1, 2) = 60.0;
	m2_times_10.At(2, 0) = 70.0;  m2_times_10.At(2, 1) = 80.0;  m2_times_10.At(2, 2) = 90.0;

	Value va_times_vb_transp(3, 3, 0);
	va_times_vb_transp.At(0, 0) = 4.0;   va_times_vb_transp.At(0, 1) = 3.0;   va_times_vb_transp.At(0, 2) = 2.0;
	va_times_vb_transp.At(1, 0) = 8.0;   va_times_vb_transp.At(1, 1) = 6.0;   va_times_vb_transp.At(1, 2) = 4.0;
	va_times_vb_transp.At(2, 0) = 12.0;  va_times_vb_transp.At(2, 1) = 9.0;   va_times_vb_transp.At(2, 2) = 6.0;

	Value size_3x6(1, 2, 0);
	size_3x6.At(0, 0) = 3.0;
	size_3x6.At(0, 1) = 6.0;

	Value size_3x3(1, 2, 0);
	size_3x3.At(0, 0) = 3.0;
	size_3x3.At(0, 1) = 3.0;

	Value size_3x1(1, 2, 0);
	size_3x1.At(0, 0) = 3.0;
	size_3x1.At(0, 1) = 1.0;

	Value size_1x3(1, 2, 0);
	size_1x3.At(0, 0) = 1.0;
	size_1x3.At(0, 1) = 3.0;

	// Check matrix dimension mismatch error
	iNumErr += ThrowTest(_T("\"hallo\"+m1"), ecEVAL);
	iNumErr += ThrowTest(_T("m1+\"hallo\""), ecEVAL);
	iNumErr += ThrowTest(_T("va+m1"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("m1+va"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("va-m1"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("m1-va"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("va*m1"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("va+eye(2)"), ecMATRIX_DIMENSION_MISMATCH);

	// Issue 63:
	iNumErr += ThrowTest(_T("0-0-eye()"), ecINVALID_NUMBER_OF_PARAMETERS);

	iNumErr += ThrowTest(_T("m1(2,3,4)"), ecINDEX_DIMENSION);
	iNumErr += ThrowTest(_T("va(2,3)"), ecINDEX_OUT_OF_BOUNDS); // va has 1 column, 3 rows -> the coulumn index is referencing the third column
	iNumErr += ThrowTest(_T("va(,1)"), ecUNEXPECTED_COMMA);
	iNumErr += ThrowTest(_T("va([1)"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("[,1]"), ecUNEXPECTED_COMMA);

	// sample expressions
	iNumErr += EqnTest(_T("m1"), unity, true);
	iNumErr += EqnTest(_T("m1*m1"), unity, true);
	iNumErr += EqnTest(_T("m1+m2"), m1_plus_m2, true);
	iNumErr += EqnTest(_T("m2-m1"), m2_minus_m1, true);
	iNumErr += EqnTest(_T("10*m2"), m2_times_10, true);
	iNumErr += EqnTest(_T("m2*10"), m2_times_10, true);
	iNumErr += EqnTest(_T("5*m2*b"), m2_times_10, true);
	iNumErr += EqnTest(_T("b*m2*5"), m2_times_10, true);
	iNumErr += EqnTest(_T("m1*va"), va, true);

	// ones
	Value ones_3(3, 1.0);
	Value ones_3x3(3, 3, 1.0);
	iNumErr += ThrowTest(_T("ones(1,2,3)"), ecINVALID_NUMBER_OF_PARAMETERS);
	iNumErr += ThrowTest(_T("ones()"), ecINVALID_NUMBER_OF_PARAMETERS);
	iNumErr += EqnTest(_T("ones(1,1)"), 1.0, true);
	iNumErr += EqnTest(_T("ones(1)"), 1.0, true);
	iNumErr += EqnTest(_T("ones(3,3)"), ones_3x3, true);
	iNumErr += EqnTest(_T("ones(3,1)"), ones_3, true);
	iNumErr += EqnTest(_T("ones(3)"), ones_3x3, true);

	iNumErr += EqnTest(_T("size(ones(3,3))"), size_3x3, true);  // check return value dimension
	iNumErr += EqnTest(_T("size(ones(1,3))"), size_1x3, true);  // check return value dimension
	iNumErr += EqnTest(_T("size(ones(3,1))"), size_3x1, true);  // check return value dimension
	iNumErr += EqnTest(_T("size(ones(3))"), size_3x3, true);  // check return value dimension

	// zeros
	iNumErr += ThrowTest(_T("zeros()"), ecINVALID_NUMBER_OF_PARAMETERS);
	iNumErr += EqnTest(_T("size(zeros(3,3))"), size_3x3, true);  // check return value dimension
	iNumErr += EqnTest(_T("size(zeros(1,3))"), size_1x3, true);  // check return value dimension
	iNumErr += EqnTest(_T("size(zeros(3,1))"), size_3x1, true);  // check return value dimension
	iNumErr += EqnTest(_T("size(zeros(3))"), size_3x3, true);  // check return value dimension

	// eye
	iNumErr += ThrowTest(_T("eye()"), ecINVALID_NUMBER_OF_PARAMETERS);
	iNumErr += EqnTest(_T("size(eye(3,3))"), size_3x3, true);  // check return value dimension
	iNumErr += EqnTest(_T("size(eye(1,3))"), size_1x3, true);  // check return value dimension
	iNumErr += EqnTest(_T("size(eye(3,1))"), size_3x1, true);  // check return value dimension
	iNumErr += EqnTest(_T("size(eye(3))"), size_3x3, true);  // check return value dimension

	iNumErr += EqnTest(_T("size(eye(3,6))"), size_3x6, true);  // check return value dimension

	// invalid dimensions and indices
	iNumErr += ThrowTest(_T("zeros(0)"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("eye(65537)"), ecEVAL);
	iNumErr += ThrowTest(_T("eye(4294967297)"), ecEVAL);
	iNumErr += ThrowTest(_T("zeros(3,3)(4294967297,1)"), ecINDEX_OUT_OF_BOUNDS);

	// transposition
	iNumErr += EqnTest(_T("va'*vb"), 16.0, true);
	iNumErr += EqnTest(_T("2*va'*vb"), 32.0, true);
	iNumErr += EqnTest(_T("va*vb'"), va_times_vb_transp, true);

	// index operator
	// erster index: Zeilenindex, zweiter index: Spaltenindex
	iNumErr += EqnTest(_T("va(1)"), 1.0, true);
	iNumErr += EqnTest(_T("va(2)"), 2.0, true);
	iNumErr += EqnTest(_T("va(3)"), 3.0, true);
	// Use two dimensional index operator on a vector
	iNumErr += EqnTest(_T("va(1,1)"), 1.0, true);
	iNumErr += EqnTest(_T("va(2,1)"), 2.0, true);
	iNumErr += EqnTest(_T("va(3,1)"), 3.0, true);

	// Now test the same with a transposed vector:
	iNumErr += EqnTest(_T("va'(1)"), 1.0, true);
	iNumErr += EqnTest(_T("va'(2)"), 2.0, true);
	iNumErr += EqnTest(_T("va'(3)"), 3.0, true);
	// Use two dimensional index operator on a vector
	iNumErr += EqnTest(_T("va'(1,1)"), 1.0, true);
	iNumErr += EqnTest(_T("va'(1,2)"), 2.0, true);
	iNumErr += EqnTest(_T("va'(1,3)"), 3.0, true);
	iNumErr += EqnTest(_T("(va')(1,3)"), 3.0, true); // <- Index operator after closing bracket is ok

	// vector creation
	iNumErr += EqnTest(_T("[1,2,3]'"), va, true);
	iNumErr += EqnTest(_T("[a,2,3]'"), va, true);		// that was an actual bug: variable a was overwritten

	// assignment to element:
	iNumErr += ThrowTest(_T("va'(1)=123"), ecASSIGNEMENT_TO_VALUE);

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestComplex()
{
	int iNumErr = 0;
	*m_stream << _T("testing complex calculations...");

	// complex numbers
	// ca=1+i, cb=2+3i, cc=3+4i
	iNumErr += EqnTest(_T("ca==1+i"), true, true);
	iNumErr += EqnTest(_T("ca==ca"), true, true);
	iNumErr += EqnTest(_T("ca!=1+i"), false, true);
	iNumErr += EqnTest(_T("ca!=ca"), false, true);
	iNumErr += EqnTest(_T("ca!=cb"), true, true);
	iNumErr += EqnTest(_T("ca!=va"), matrix_type(3, Value(true)), true);
	iNumErr += EqnTest(_T("ca==va"), matrix_type(3, Value(false)), true);

	// When comparing complex number Matlab/Octave compare only the real part
	// I'll do the same...
	iNumErr += EqnTest(_T("ca<10+i"), true, true);
	iNumErr += EqnTest(_T("ca>10+i"), false, true);
	iNumErr += EqnTest(_T("ca<=10+i"), true, true);
	iNumErr += EqnTest(_T("ca>=10+i"), false, true);
	iNumErr += EqnTest(_T("ca<=1"), true, true);
	iNumErr += EqnTest(_T("ca>=1"), true, true);

	// Issue #107 (https://github.com/beltoforion/muparserx/issues/107)
	iNumErr += EqnTest(_T("cb*=cc"), cmplx_type(-6, 17), true, 2, true);

	// complex numbers
	iNumErr += EqnTest(_T("i*i"), -1.0, true, 0);
	iNumErr += EqnTest(_T("1i"), cmplx_type(0, 1), true, 0);
	iNumErr += EqnTest(_T("norm(3+4i)"), 25.0, true, 0);
	iNumErr += EqnTest(_T("norm(4i+3)"), 25.0, true, 0);
	iNumErr += EqnTest(_T("norm(3i+4)"), 25.0, true, 0);
	iNumErr += EqnTest(_T("real(4.1i+3.1)"), (float_type)3.1, true, 0);
	iNumErr += EqnTest(_T("imag(3.1i+4.1)"), (float_type)3.1, true, 0);
	iNumErr += EqnTest(_T("real(3.1)"), (float_type)3.1, true, 0);
	iNumErr += EqnTest(_T("imag(2.1i)"), (float_type)2.1, true, 0);
	iNumErr += EqnTest(_T("-(4i+5)"), cmplx_type(-5, -4), true, 0);
	iNumErr += EqnTest(_T("sqrt(-1)"), cmplx_type(0, 1), true, 0);
	iNumErr += EqnTest(_T("(-1)^0.5"), cmplx_type(0, 1), true, 0);
	iNumErr += EqnTest(_T("(-3)^(4/3)"), std::pow(cmplx_type(-3, 0),
		cmplx_type(4.0 / 3, 0)), true, 0);

	// Issue 41:  Complex pow of small numbers zeros out the imaginary part
	//            https://code.google.com/p/muparserx/issues/detail?id=41
	iNumErr += EqnTest(_T("(1e-15 + 1e-15*i) ^ 2"), std::pow(cmplx_type(1e-15, 1e-15), 2), true, 0);

	iNumErr += EqnTest(_T("sqrt(i*i)"), cmplx_type(0, 1), true, 0);
	iNumErr += EqnTest(_T("sqrt(f)"), cmplx_type(0, 1), true, 1);
	iNumErr += EqnTest(_T("sqrt(2-3)"), cmplx_type(0, 1), true, 0);
	iNumErr += EqnTest(_T("sqrt(a-b)"), cmplx_type(0, 1), true, 2);
	iNumErr += EqnTest(_T("sqrt((2-3))"), cmplx_type(0, 1), true, 0);
	iNumErr += EqnTest(_T("sqrt((a-b))"), cmplx_type(0, 1), true, 2);
	iNumErr += EqnTest(_T("sqrt(-(1))"), cmplx_type(0, 1), true, 0);
	iNumErr += EqnTest(_T("sqrt((-1))"), cmplx_type(0, 1), true, 0);
	iNumErr += EqnTest(_T("sqrt(-(-1))"), cmplx_type(1, 0), true, 0);
	iNumErr += EqnTest(_T("sqrt(1)"), cmplx_type(1, 0), true, 0);
	iNumErr += EqnTest(_T("a=1+2i"), cmplx_type(1, 2), true, 1);
	iNumErr += EqnTest(_T("-(1+2i)"), cmplx_type(-1, -2), true, 0);
	iNumErr += EqnTest(_T("-(-1-2i)"), cmplx_type(1, 2), true, 0);
	iNumErr += EqnTest(_T("a*i"), cmplx_type(0, 1), true, 1);
	iNumErr += EqnTest(_T("-(a+b*i)"), cmplx_type(-1, -2), true, 2);
	iNumErr += EqnTest(_T("-(-a-b*i)"), cmplx_type(1, 2), true, 2);
	iNumErr += EqnTest(_T("(2+4i)*(8-6i)"), cmplx_type(40, 20), true, 0);

	// Issue 17:  Wrong result on complex power.
	iNumErr += EqnTest(_T("(-0.27 + 0.66*i)^2"), cmplx_type(-0.3627, -0.3564), true, 0);
	iNumErr += EqnTest(_T("(-1+5i)^2"), cmplx_type(-24, -10), true, 0);

	iNumErr += EqnTest(_T("c=(a=1+2i)"), cmplx_type(1, 2), true, 2);

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestParserValue()
{
	int iNumErr = 0;
	*m_stream << _T("testing parser value types...");

	// Define values and variables for each type
	Value bVal = true;
	Value fVal = (float_type)3.14;
	Value sVal = string_type(_T("hello world"));
	Value sVal1 = _T("hello world");   // Test assignment from const char* to string
	Value cVal = cmplx_type(1, 1);
	Value aVal(2, 0);
	aVal.At(0) = (float_type)2.0;
	aVal.At(1) = (float_type)3.0;

	// Create a 3x3 matrix
	Value matrix(3, 0);
	matrix.At(0) = Value(3, 0);
	matrix.At(1) = Value(3, 0);
	matrix.At(2) = Value(3, 0);

	Variable bVar(&bVal),
		fVar(&fVal),
		sVar(&sVal),
		sVar1(&sVal1),
		cVar(&cVal),
		aVar(&aVal);

	// Check the value types
	try
	{
		// Test if matrix values do work
		if (!matrix.IsMatrix() || matrix.GetRows() != 3)
			iNumErr++;

		std::size_t sz = matrix.GetRows();
		for (std::size_t i = 0; i < sz; ++i)
		{
			std::size_t dim_row = matrix.At(static_cast<int>(i)).GetRows();
			if (dim_row != 3)
			{
				iNumErr++;
				console() << _T("\n  Array dimension mismatch in matrix row ") << i
					<< _T(" (expected=3; dim=") << dim_row << _T(")");
			}
		}

		// test type checking of values
		if (!fVal.IsScalar() || fVal.IsMatrix() || fVal.GetType() != 'f') iNumErr++;
		if (!cVal.IsScalar() || cVal.IsMatrix() || cVal.GetType() != 'c') iNumErr++;
		if (aVal.IsScalar() || !aVal.IsMatrix() || aVal.GetType() != 'm') iNumErr++;
		if (sVal.IsScalar() || sVal.IsMatrix() || sVal.GetType() != 's') iNumErr++;
		if (sVal1.IsScalar() || sVal1.IsMatrix() || sVal1.GetType() != 's') iNumErr++;
		if (bVal.IsScalar() || bVal.IsMatrix() || bVal.GetType() != 'b') iNumErr++;

		// test type checking of variables
		if (!fVar.IsScalar() || fVar.IsMatrix() || fVar.GetType() != 'f')  iNumErr++;
		if (!cVar.IsScalar() || cVar.IsMatrix() || cVar.GetType() != 'c')  iNumErr++;
		if (aVar.IsScalar() || !aVar.IsMatrix() || aVar.GetType() != 'm')  iNumErr++;
		if (sVar.IsScalar() || sVar.IsMatrix() || sVar.GetType() != 's')  iNumErr++;
		if (sVar1.IsScalar() || sVar1.IsMatrix() || sVar1.GetType() != 's') iNumErr++;
		if (bVar.IsScalar() || bVar.IsMatrix() || bVar.GetType() != 'b')  iNumErr++;

		// Issue 33: https://code.google.com/p/muparserx/issues/detail?id=33
		// Remark: Type information was not properly set when invoking +=, -= operators
		{
			Value x = 1.0;
			Value y = cmplx_type(0, 1);
			x += y;
			if (x.GetImag() != 1 || x.GetFloat() != 1 || x.GetType() != 'c')
			{
				*m_stream << _T("\nValue::operator+=(...) failed.");
				iNumErr++;
			}

			x = 1.0;
			y = cmplx_type(0, 1);
			x -= y;
			if (x.GetImag() != -1 || x.GetFloat() != 1 || x.GetType() != 'c')
			{
				*m_stream << _T("\nValue::operator-=(...) failed.");
				iNumErr++;
			}
		}
	}
	catch (...)
	{
		iNumErr++;
	}

	bool bError;

#define VALUE_THROWCHECK(VAR, FAIL, MEMBER) \
    bError = (FAIL);                        \
    try                                     \
    {                                       \
    VAR.MEMBER();                         \
    }                                       \
    catch (...)                              \
    {                                       \
    bError ^= true;                      \
    }                                       \
    iNumErr += (bError) ? 1 : 0;            \
    c_iCount++;

	// Check if the getter functions really throw an exception
	// when used with an incorrect value type
	// Case 1:  test float values
	VALUE_THROWCHECK(fVal, false, GetFloat)
		VALUE_THROWCHECK(fVal, false, GetImag)
		VALUE_THROWCHECK(fVal, true, GetBool)
		VALUE_THROWCHECK(fVal, true, GetString)
		VALUE_THROWCHECK(fVal, true, GetArray)
		// for variables
		VALUE_THROWCHECK(fVar, false, GetFloat)
		VALUE_THROWCHECK(fVar, false, GetImag)
		VALUE_THROWCHECK(fVar, true, GetBool)
		VALUE_THROWCHECK(fVar, true, GetString)
		VALUE_THROWCHECK(fVar, true, GetArray)

		// Case 2:  test bool values
		VALUE_THROWCHECK(bVal, false, GetFloat)
		VALUE_THROWCHECK(bVal, true, GetImag)
		VALUE_THROWCHECK(bVal, false, GetBool)
		VALUE_THROWCHECK(bVal, true, GetString)
		VALUE_THROWCHECK(bVal, true, GetArray)
		// for variables
		VALUE_THROWCHECK(bVar, false, GetFloat)
		VALUE_THROWCHECK(bVar, true, GetImag)
		VALUE_THROWCHECK(bVar, false, GetBool)
		VALUE_THROWCHECK(bVar, true, GetString)
		VALUE_THROWCHECK(bVar, true, GetArray)

		// Case 3:  test string values
		//    VALUE_THROWCHECK(sVal, true,  GetFloat)
		VALUE_THROWCHECK(sVal, true, GetImag)
		VALUE_THROWCHECK(sVal, true, GetBool)
		VALUE_THROWCHECK(sVal, false, GetString)
		VALUE_THROWCHECK(sVal, true, GetArray)
		// for variables
		//    VALUE_THROWCHECK(sVar, true,  GetFloat)
		VALUE_THROWCHECK(sVar, true, GetImag)
		VALUE_THROWCHECK(sVar, true, GetBool)
		VALUE_THROWCHECK(sVar, false, GetString)
		VALUE_THROWCHECK(sVar, true, GetArray)

		// Case 4:  test array values
		//    VALUE_THROWCHECK(aVal, true,  GetFloat)
		VALUE_THROWCHECK(aVal, true, GetImag)
		VALUE_THROWCHECK(aVal, true, GetBool)
		VALUE_THROWCHECK(aVal, true, GetString)
		VALUE_THROWCHECK(aVal, false, GetArray)
		// for variables
		//    VALUE_THROWCHECK(aVar, true,  GetFloat)
		VALUE_THROWCHECK(aVar, true, GetImag)
		VALUE_THROWCHECK(aVar, true, GetBool)
		VALUE_THROWCHECK(aVar, true, GetString)
		VALUE_THROWCHECK(aVar, false, GetArray)

		// Case 5:  test complex values
		//    VALUE_THROWCHECK(cVal, false,  GetFloat)
		VALUE_THROWCHECK(cVal, false, GetImag)
		VALUE_THROWCHECK(cVal, true, GetBool)
		VALUE_THROWCHECK(cVal, true, GetString)
		VALUE_THROWCHECK(cVal, true, GetArray)
		// for variables
		//    VALUE_THROWCHECK(cVar, false,  GetFloat)
		VALUE_THROWCHECK(cVar, false, GetImag)
		VALUE_THROWCHECK(cVar, true, GetBool)
		VALUE_THROWCHECK(cVar, true, GetString)
		VALUE_THROWCHECK(cVar, true, GetArray)
#undef VALUE_THROWCHECK

		Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestErrorCodes()
{
	int  iNumErr = 0;
	*m_stream << _T("testing error codes...");

	iNumErr += ThrowTest(_T("a,b"), ecUNEXPECTED_COMMA);
	iNumErr += ThrowTest(_T("(a,b)"), ecUNEXPECTED_COMMA);
	iNumErr += ThrowTest(_T("((a,b))"), ecUNEXPECTED_COMMA);
	iNumErr += ThrowTest(_T("2*1,2"), ecUNEXPECTED_COMMA);
	iNumErr += ThrowTest(_T("sin(1,2)"), ecTOO_MANY_PARAMS);

	// Invalid expression
	// Issue 20: http://code.google.com/p/muparserx/issues/detail?id=20
	iNumErr += ThrowTest(_T(" "), ecUNEXPECTED_EOF);

	iNumErr += ThrowTest(_T("sin(nonexistent_var)"), ecUNASSIGNABLE_TOKEN, 4, _T("nonexistent_var"));

	// Invalid function argument types
	iNumErr += ThrowTest(_T("sin(\"test\")"), ecEVAL, 0);
	iNumErr += ThrowTest(_T("max(1, \"test\")"), ecEVAL, 0);
	iNumErr += ThrowTest(_T("max(1,sin(8), \"t\")"), ecEVAL, 0);
	iNumErr += ThrowTest(_T("str2dbl(sin(3.14))"), ecEVAL, 0);

	// Invalid unary operator argument types
	iNumErr += ThrowTest(_T("\"test\"!"), ecEVAL, 6); // (the factorial can only be applied to integers)
	iNumErr += ThrowTest(_T("(1+3i)/(8*9i)+\"hallo\""), ecEVAL);
	iNumErr += ThrowTest(_T("(1+3i)/(8*9i)-\"hallo\""), ecEVAL);
	iNumErr += ThrowTest(_T("(1+3i)/(8*9i)*\"hallo\""), ecEVAL);
	iNumErr += ThrowTest(_T("(1+3i)/(8*9i)/\"hallo\""), ecEVAL);

	// Type conflicts in binary operators
	iNumErr += ThrowTest(_T("\"test\" // 8"), ecEVAL, 7);
	iNumErr += ThrowTest(_T("8//\"test\""), ecEVAL, 1);
	iNumErr += ThrowTest(_T("5//8"), ecEVAL, 1);
	iNumErr += ThrowTest(_T("\"t\"//sin(8)"), ecEVAL, 3);
	iNumErr += ThrowTest(_T("sin(8)//\"t\""), ecEVAL, 6);

	// Unexpected end of expression
	iNumErr += ThrowTest(_T("3+"), ecUNEXPECTED_EOF);
	iNumErr += ThrowTest(_T("8*"), ecUNEXPECTED_EOF);
	iNumErr += ThrowTest(_T("3+("), ecUNEXPECTED_EOF);
	iNumErr += ThrowTest(_T("3+sin"), ecUNEXPECTED_EOF);
	iNumErr += ThrowTest(_T("(2+"), ecUNEXPECTED_EOF);

	iNumErr += ThrowTest(_T("3+)"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("3)"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("(3))"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("()"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("(2+)"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("sin(cos)"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("sin(())"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("sin()"), ecTOO_FEW_PARAMS);
	iNumErr += ThrowTest(_T("sin)"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("pi)"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("a)"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("2(-m)"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("2(m)"), ecUNEXPECTED_PARENS);

	iNumErr += ThrowTest(_T("(1+2"), ecMISSING_PARENS);
	iNumErr += ThrowTest(_T("((3)"), ecMISSING_PARENS);
	iNumErr += ThrowTest(_T("(1,2)"), ecUNEXPECTED_COMMA, 2);
	iNumErr += ThrowTest(_T("1+(2,3)*max(4,5)"), ecUNEXPECTED_COMMA, 4);
	iNumErr += ThrowTest(_T("sin((1,2))"), ecUNEXPECTED_COMMA, 6);

	// The second operand of && and || must be boolean too
	iNumErr += ThrowTest(_T("true && 1"), ecTYPE_CONFLICT);
	iNumErr += ThrowTest(_T("false || 1"), ecTYPE_CONFLICT);
	iNumErr += EqnTest(_T("false && 1"), false, true);

	// Strings and empty matrices are not numbers
	Value empty(_T('m')), vec(1, 3, 2.0);
	for (const char_type *szExpr : { _T("\"abc\"^2"), _T("2^\"abc\""), _T("\"abc\"\\2"), _T("sqrt(\"abc\")"), _T("sin(\"abc\")"), 
		_T("exp(\"abc\")"), _T("pow(\"abc\",2)"), _T("str2dbl(\"abc\")"), _T("str2dbl(\"\")"), _T("sin(idx)"), _T("max(idx)"), _T("min(idx)"), 
		_T("idx+1"), _T("vec[idx]"), _T("vec[idx,0]"), _T("vec[0,idx]"), _T("ones(1,2e8)"), _T("1:2e9"), _T("(1:20000)'*(1:20000)") })
	{
		for (unsigned package : { pckALL_COMPLEX, pckALL_NON_COMPLEX })
		{
			ParserX p(package);
			if (m_bMatlabIndex)
				p.SetIndexStyle(idxPARENTHESES, 1);
			p.DefineVar(_T("idx"), Variable(&empty));
			p.DefineVar(_T("vec"), Variable(&vec));
			p.SetExpr(szExpr);
			ParserTester::c_iCount++;
			try
			{
				Value result = p.Eval();
				*m_stream << _T("\n  ") << szExpr << _T(" must be an error but returned ") << result;
				iNumErr++;
			}
			catch (ParserError&)
			{}
		}
	}

	// Error messages must name the operator and the argument that caused the error
	const char_type *szMsg[][2] = {
		{ _T("true*2"),    _T("Argument 1 of function/operator \"*\" is of type 'b' whereas type 'f' was expected.") },
		{ _T("2*true"),    _T("Argument 2 of function/operator \"*\" is of type 'b' whereas type 'f' was expected.") },
		{ _T("7>\"a\""), _T("Argument 2 of function/operator \">\" is of type 's' whereas type 'i' was expected.") },
		{ _T("\"a\"<7"), _T("Argument 1 of function/operator \"<\" is of type 's' whereas type 'i' was expected.") },
		{ _T("[true]>=1"), _T("Argument 1 of function/operator \">=\" is of type 'b' whereas type 'i' was expected.") },
		{ _T("[true false]+[true false]"), _T("Argument 1 of function/operator \"+\" is of type 'b' whereas type 'f' was expected.") },
	};

	for (const auto &sz : szMsg)
	{
		ParserX p;
		p.SetExpr(sz[0]);
		ParserTester::c_iCount++;
		string_type sMsg;
		try { p.Eval(); }
		catch (ParserError &e) { sMsg = e.GetMsg(); }

		if (sMsg.find(sz[1]) == string_type::npos)
		{
			*m_stream << _T("\n  ") << sz[0] << _T(": unexpected error message: ") << sMsg;
			iNumErr++;
		}
	}

	iNumErr += EqnTest(_T("1:1/0:5"), (float_type)1.0, true);
	for (const char_type *szExpr : { _T("171! == 1/0"), _T("1e10! == 1/0"), _T("1e18! == 1/0"), _T("1e19! == 1/0"), _T("1e300! == 1/0"), _T("(1/0)! == 1/0") })
		iNumErr += EqnTest(szExpr, true, true);

	iNumErr += ThrowTest(_T("2.5!"), ecEVAL);
	iNumErr += ThrowTest(_T("(0/0)!"), ecEVAL);
	iNumErr += ThrowTest(_T("(-1e19)!"), ecDOMAIN_ERROR);
	iNumErr += EqnTest(_T("170! < 1/0"), true, true);
	iNumErr += EqnTest(_T("0b11k+0x10k"), (float_type)19000.0, true);
	iNumErr += EqnTest(_T("str2dbl(\"2.5\")"), (float_type)2.5, true);

	// The behaviour in the next function depends on whether
	// implicit variable creation is allowed or not. (momentarily its active)
	iNumErr += ThrowTest(_T("5z)"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("sin(3)xyz"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("5t6"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("5 t 6"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("ksdfj"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("-m"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("m4"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("sin(m)"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("m m"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("m(8)"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("4 + m"), ecUNASSIGNABLE_TOKEN);

	// unexpected operator
	iNumErr += ThrowTest(_T("5+*3)"), ecUNEXPECTED_OPERATOR);

	// unexpected comma (used without a function)
	iNumErr += ThrowTest(_T(",3"), ecUNEXPECTED_COMMA);
	iNumErr += ThrowTest(_T("sin(,sin(8))"), ecUNEXPECTED_COMMA);

	// unexpected variable
	iNumErr += ThrowTest(_T("a _xxx_ b"), ecUNASSIGNABLE_TOKEN, 2);   // if a variable factory is installed ecUNEXPECTED_VAR

	iNumErr += ThrowTest(_T("sin(3)cos(3)"), ecUNEXPECTED_FUN);
	iNumErr += ThrowTest(_T("sin(3)3"), ecUNEXPECTED_VAL);
	iNumErr += ThrowTest(_T("sin(3)+"), ecUNEXPECTED_EOF);

	// value recognition
	iNumErr += ThrowTest(_T("0x"), ecUNASSIGNABLE_TOKEN);  // incomplete hex value
	iNumErr += ThrowTest(_T("1+0x"), ecUNASSIGNABLE_TOKEN);  // incomplete hex value
	iNumErr += ThrowTest(_T("a+0x"), ecUNASSIGNABLE_TOKEN);  // incomplete hex value

	// index operator
	iNumErr += ThrowTest(_T("3![1]"), ecINDEX_OUT_OF_BOUNDS);  // Indexing a scalar is ok, but this index is out of bounds (0 would be ok)
	iNumErr += ThrowTest(_T("min(3,]"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("sin(]"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("va()"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("3+]"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("sin[a)"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("1+[8"), ecMISSING_SQR_BRACKET);
	iNumErr += ThrowTest(_T("1[8]"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("1]"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("]1"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("va[3]"), ecINDEX_OUT_OF_BOUNDS);
	iNumErr += ThrowTest(_T("va(1)"), ecUNEXPECTED_PARENS);

	// test for #117
	iNumErr += ThrowTest(_T("returnFalse()==0"), ecEVAL);

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestStringFun()
{
	int  iNumErr = 0;
	*m_stream << _T("testing string functions...");

	// escape sequences
	iNumErr += EqnTest(_T("\"\\\"quoted_string\\\"\""), _T("\"quoted_string\""), true); // "\"quoted_string\"" -> "quoted_string"
	iNumErr += EqnTest(_T("\"\\\"\\\"\""), _T("\"\""), true);                           // "\"\""              -> ""
	iNumErr += EqnTest(_T("\"\\\\\""), _T("\\"), true);                                 // "\\"                -> \     (single backslash)

	// String functions
	iNumErr += EqnTest(_T("strlen(\"12345\")"), 5.0, true);
	iNumErr += EqnTest(_T("strlen(toupper(\"abcde\"))"), 5.0, true);
	iNumErr += EqnTest(_T("sin(0)+(float)strlen(\"12345\")"), (float_type)5.0, true);
	iNumErr += EqnTest(_T("10*(float)strlen(toupper(\"12345\"))"), (float_type)50.0, true);
	iNumErr += EqnTest(_T("\"hello \"//\"world\""), string_type(_T("hello world")), true);
	iNumErr += EqnTest(_T("toupper(\"hello \")//\"world\""), string_type(_T("HELLO world")), true);
	iNumErr += EqnTest(_T("\"hello \"//toupper(\"world\")//\" !!!\""), string_type(_T("hello WORLD !!!")), true);

	// Formatted output
	const char_type *szFormat[][2] = {
		{ _T("format(\"abc\")"), _T("abc") },
		{ _T("format(\"\")"), _T("") },
		{ _T("format(\"100%%\")"), _T("100%") },
		{ _T("format(\"%d: %.2f\", 1, 2.5)"), _T("1: 2.50") },
		{ _T("format(\"%5d|%-5d|%05d|%+d\", 42, 42, 42, 42)"), _T("   42|42   |00042|+42") },
		{ _T("format(\"%i %u %x %X %#x %o\", -3, 3, 255, 255, 255, 8)"), _T("-3 3 ff FF 0xff 10") },
		{ _T("format(\"%e %G\", 1500, 0.5)"), _T("1.500000e+03 0.5") },
		{ _T("format(\"%8.3f|%-8.1f|\", pi, 2)"), _T("   3.142|2.0     |") },
		{ _T("format(\"%.f %.0f\", 2.6, 2.6)"), _T("3 3") },
		{ _T("format(\"%#d\", 5)"), _T("5") },
		{ _T("format(\"%s|%5s|%-5s|%.2s\", \"abc\", \"abc\", \"abc\", \"abc\")"), _T("abc|  abc|abc  |ab") },
		{ _T("format(\"%s %s %s %s\", 2.5, true, 1+2i, [1 2;3 4])"), _T("2.5 true 1+2i [1, 2; 3, 4]") },
		{ _T("format(\"%s\", \"%d %n\")"), _T("%d %n") },
		{ _T("format(\"%d\", 2^53)"), _T("9007199254740992") },
		{ _T("format(\"%d\\n\", 5)"), _T("5\n") },
		{ _T("toupper(format(\"%x\", 171))//\"h\""), _T("ABh") },
	};

	for (const auto &sz : szFormat)
		iNumErr += EqnTest(sz[0], string_type(sz[1]), true);

	iNumErr += EqnTest(_T("strlen(format(\"%999.999f\", 1e300))"), (float_type)1301.0, true);
	iNumErr += ThrowTest(_T("format()"), ecTOO_FEW_PARAMS);
	for (const char_type *szExpr : { _T("format(5)"), _T("format(\"%d\")"), _T("format(\"%d\", 1, 2)"), _T("format(\"a\", 1)"), 
		_T("format(\"%d\", 2.5)"), _T("format(\"%d\", 1e19)"), _T("format(\"%d\", \"a\")"), _T("format(\"%f\", 1+2i)"), 
		_T("format(\"%f\", [1 2])"), _T("format(\"%d\", true)"), _T("format(\"%\", 1)"), _T("format(\"%5\", 1)"), _T("format(\"%5.\", 1)"), 
		_T("format(\"%n\", 1)"), _T("format(\"%p\", 1)"), _T("format(\"%c\", 1)"), _T("format(\"%ld\", 1)"), _T("format(\"%*d\", 1, 2)"), 
		_T("format(\"%1000d\", 1)"), _T("format(\"%.99999999999f\", 1)"), _T("format(\"%2$d\", 1, 2)") })
		iNumErr += ThrowTest(szExpr, ecEVAL);

	Assessment(iNumErr);

	return iNumErr;
}

//---------------------------------------------------------------------------
/** \brief A user defined postfix operator. */
class OprtScale : public IOprtPostfix
{
public:
	OprtScale(const char_type *szIdent, float_type factor)
		:IOprtPostfix(szIdent)
		,m_factor(factor)
	{}

	virtual void Eval(ptr_val_type *stack, int, int) override { Return(stack, 0, stack[0]->GetFloat() * m_factor); }
	virtual const char_type* GetDesc() const override { return _T(""); }
	virtual IToken* Clone() const override { return new OprtScale(*this); }

private:
	float_type m_factor;
};

//---------------------------------------------------------------------------
int ParserTester::TestPostfix()
{
	int iNumErr = 0;
	*m_stream << _T("testing postfix operators...");

	// application
	iNumErr += EqnTest(_T("1n"), (float_type)1e-9, true);
	iNumErr += EqnTest(_T("8n"), (float_type)8e-9, true);
	iNumErr += EqnTest(_T("8n"), (float_type)123.0, false);
	iNumErr += EqnTest(_T("3m+5"), (float_type)5.003, true);
	iNumErr += EqnTest(_T("1000m"), (float_type)1.0, true);
	iNumErr += EqnTest(_T("2.5k"), (float_type)2500, true);
	iNumErr += EqnTest(_T(".5M"), (float_type)5e5, true);
	iNumErr += EqnTest(_T("1e3G"), (float_type)1e12, true);
	iNumErr += EqnTest(_T("3u*1M"), (float_type)3.0, true);
	iNumErr += EqnTest(_T("[1k 2k][1]"), (float_type)2000, true);
	iNumErr += ThrowTest(_T("1000 m"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("(a)m"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("pi k"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("5k2"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("5km"), ecUNASSIGNABLE_TOKEN);

	// The prefixes are not reserved
	for (const char_type *szName : { _T("n"), _T("u"), _T("m"), _T("k"), _T("M"), _T("G") })
	{
		c_iCount += 2;
		try
		{
			Value val((float_type)7);
			ParserX p;
			p.DefineVar(szName, Variable(&val));
			p.SetExpr(string_type(szName) + _T("+1k"));
			if (p.Eval().GetFloat() != 1007)
				iNumErr++;

			// Without the package this is just a number followed by a name
			ParserX p2(pckALL_COMPLEX & ~pckUNIT);
			p2.SetExpr(string_type(_T("5")) + szName);
			p2.Eval();
			iNumErr++;
		}
		catch (ParserError &e)
		{
			if (e.GetCode() != ecUNASSIGNABLE_TOKEN)
				iNumErr++;
		}
	}

	iNumErr += EqnTest(_T("-2m"), (float_type)-2e-3, true);
	iNumErr += EqnTest(_T("a++b"), 3.0, true);
	iNumErr += EqnTest(_T("a ++ b"), 3.0, true);
	iNumErr += EqnTest(_T("1++2"), 3.0, true);
	iNumErr += EqnTest(_T("1 ++ 2"), 3.0, true);
	// some incorrect results
	iNumErr += EqnTest(_T("1000m"), (float_type)0.1, false);
	// Issue #134: overlapping postfix operators in either registration order.
	for (bool longerFirst : {false, true})
	{
		ParserX p(pckCOMMON | pckNON_COMPLEX);
		TokenPtr<IOprtPostfix> m(new OprtScale(_T("m"), 1e-3)), mm(new OprtScale(_T("mm"), 1e3));
		p.DefinePostfixOprt(longerFirst ? mm : m);
		p.DefinePostfixOprt(longerFirst ? m : mm);

		p.SetExpr(_T("1mm"));
		if (p.Eval().GetFloat() != 1000.)
			iNumErr++;

		p.SetExpr(_T("1000m+3mm+5"));
		if (p.Eval().GetFloat() != 3006.)
			iNumErr++;

		p.SetExpr(_T("1mmx"));
		try
		{
			p.Eval();
			iNumErr++;
		}
		catch (ParserError &e)
		{
			if (e.GetCode() != ecUNASSIGNABLE_TOKEN || e.GetPos() != 3 || e.GetContext().Ident != _T("x"))
				iNumErr++;
		}
		c_iCount += 3;
	}

	// factorial operator
	iNumErr += EqnTest(_T("5!"), 120.0, true);
	iNumErr += EqnTest(_T("-5!"), -120.0, true);
	iNumErr += ThrowTest(_T("(-5)!"), ecDOMAIN_ERROR);

	// Special tests for systems not supporting IEEE 754
	if (!std::numeric_limits<float_type>::is_iec559)
	{
		iNumErr += ThrowTest(_T("123456!"), ecOVERFLOW);
	}

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestInfix()
{
	int iNumErr = 0;
	*m_stream << _T("testing infix operators...");

	float_type a = 1;
	float_type b = 2;

	iNumErr += EqnTest(_T("-1"), (float_type)-1.0, true);
	iNumErr += EqnTest(_T("-(-1)"), (float_type)1.0, true);
	iNumErr += EqnTest(_T("-(-1)*2"), (float_type)2.0, true);
	iNumErr += EqnTest(_T("-(-2)*sqrt(4)"), (float_type)4.0, true);
	iNumErr += EqnTest(_T("-a"), -a, true);
	iNumErr += EqnTest(_T("-(a)"), -(a), true);
	iNumErr += EqnTest(_T("-(-a)"), -(-a), true);
	iNumErr += EqnTest(_T("-(-a)*2"), -(-a) * 2, true);
	iNumErr += EqnTest(_T("-(8)"), (float_type)-8.0, true);
	iNumErr += EqnTest(_T("-8"), (float_type)-8.0, true);
	iNumErr += EqnTest(_T("-(2+1)"), (float_type)-3.0, true);
	//iNumErr += EqnTest("-(f1of1(1+2*3)+1*2)", -9.0, true);
	//iNumErr += EqnTest("-(-f1of1(1+2*3)+1*2)", 5.0, true);
	iNumErr += EqnTest(_T("-sin(8)"), (float_type)-0.989358, true);
	iNumErr += EqnTest(_T("-sin(8)"), (float_type)0.989358, false);
	iNumErr += EqnTest(_T("3-(-a)"), (float_type)4.0, true);
	iNumErr += EqnTest(_T("3--a"), (float_type)4.0, true);
	iNumErr += EqnTest(_T("2++4"), (float_type)6.0, true);
	iNumErr += EqnTest(_T("--1"), (float_type)1.0, true);

	// sign precedence
	// Issue 14: https://code.google.com/p/muparserx/issues/detail?id=14
	iNumErr += EqnTest(_T("-3^2"), -9.0, true);
	iNumErr += EqnTest(_T("-b^2^3-b^8"), -std::pow(b, std::pow(2.0, 3.0)) - std::pow(b, 8), true);

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestMultiArg()
{
	int iNumErr = 0;
	*m_stream << _T("testing multiarg functions...");

	// Multiarg functions being called without any parameters
	iNumErr += ThrowTest(_T("min()"), ecTOO_FEW_PARAMS);
	iNumErr += ThrowTest(_T("max()"), ecTOO_FEW_PARAMS);
	iNumErr += ThrowTest(_T("sum()"), ecTOO_FEW_PARAMS);

	// application
	iNumErr += EqnTest(_T("max(1,8,9,(int)6)"), (float_type)9.0, true);
	iNumErr += EqnTest(_T("max((int)6, 1+2, 4, -9)"), (float_type)6.0, true);
	iNumErr += EqnTest(_T("min((int)6, 1+2, 4, -9)"), (float_type)-9.0, true);

	//
	iNumErr += EqnTest(_T("a=test0()"), (float_type)0, true);
	iNumErr += EqnTest(_T("b=a+test0()"), (float_type)1, true);

	// Functions with more return values than arguments: only the first value is used, 
	// a variable used as argument must not be modified
	iNumErr += EqnTest(_T("multiret(a)"), (float_type)1.0, true);
	iNumErr += EqnTest(_T("multiret(b)*10+b"), (float_type)22.0, true);
	iNumErr += EqnTest(_T("a+b*multiret(c)"), (float_type)7.0, true);
	iNumErr += EqnTest(_T("sum(a,b,multiret(multiret(c)),a)"), (float_type)7.0, true);
	iNumErr += EqnTest(_T("va[multiret(a)-1]"), (float_type)1.0, true);

	// Return value refers to the stack position it is written to
	iNumErr += EqnTest(_T("first(m2)"), (float_type)1.0, true);
	iNumErr += EqnTest(_T("first(m2*2)"), (float_type)2.0, true);
	iNumErr += EqnTest(_T("first(va[2])+va[2]"), (float_type)6.0, true);

	// added as response to this bugreport:
	// http://code.google.com/p/muparserx/issues/detail?id=1
	// cause of the error: Function tokens were not cloned in the tokenreader when beeing found.
	//                     a pointer to the one and only function onject was returned instead
	//                     consequently the argument counter was overwritten by the second function call
	//                     causing an assertion later on.
	iNumErr += EqnTest(_T("sum(1,2)/sum(3,4)"), (float_type)0.428571, true);
	iNumErr += EqnTest(_T("3/sum(3,4,5)"), (float_type)0.25, true);
	iNumErr += EqnTest(_T("sum(3)/sum(3,4,5)"), (float_type)0.25, true);
	iNumErr += EqnTest(_T("sum(3)+sum(3,4,5)"), (float_type)15, true);
	iNumErr += EqnTest(_T("sum(1,2)/sum(3,4,5)"), (float_type)0.25, true);

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestVector()
{
	int  iNumErr = 0;
	*m_stream << _T("testing vector operations...");
	m_bMatlabIndex = true;

	// Vector operations
	iNumErr += ThrowTest(_T("va+vc"), ecMATRIX_DIMENSION_MISMATCH);   // fail: vectors of different size
	iNumErr += ThrowTest(_T("va-vc"), ecMATRIX_DIMENSION_MISMATCH);   // fail: vectors of different size
	iNumErr += ThrowTest(_T("va*vc"), ecMATRIX_DIMENSION_MISMATCH);   // fail: vectors of different size
	iNumErr += ThrowTest(_T("va*vb"), ecMATRIX_DIMENSION_MISMATCH);   // fail: matrix dimension mismatch
	iNumErr += ThrowTest(_T("va*va"), ecMATRIX_DIMENSION_MISMATCH);   // fail: matrix dimension mismatch
	iNumErr += ThrowTest(_T("(va*vb)*b"), ecMATRIX_DIMENSION_MISMATCH);   // fail: matrix dimension mismatch
	iNumErr += ThrowTest(_T("va(1.23)"), ecTYPE_CONFLICT_IDX, 7);   // fail: float value used as index
	iNumErr += ThrowTest(_T("va(sin(8))"), ecTYPE_CONFLICT_IDX, 9);   // fail: float value used as index
	iNumErr += ThrowTest(_T("va(-1)"), ecINDEX_OUT_OF_BOUNDS); // fail: negative value used as an index
	iNumErr += ThrowTest(_T("va(c+1)"), ecINDEX_OUT_OF_BOUNDS);
	iNumErr += ThrowTest(_T("va((4))"), ecINDEX_OUT_OF_BOUNDS);
	iNumErr += ThrowTest(_T("a(2)"), ecINDEX_OUT_OF_BOUNDS); // indexing a scalar is ok, but this index is out of bounds (1 would be ok...)
	iNumErr += ThrowTest(_T("va(1"), ecMISSING_PARENS);
	iNumErr += ThrowTest(_T("va(1)]"), ecUNEXPECTED_SQR_BRACKET);

	Value v(3, 0);
	v.At(0) = (float_type)5.0;
	v.At(1) = (float_type)5.0;
	v.At(2) = (float_type)5.0;
	iNumErr += EqnTest(_T("va+vb"), v, true);

	v.At(0) = (float_type)5.0;
	v.At(1) = (float_type)5.0;
	v.At(2) = (float_type)6.0;
	iNumErr += EqnTest(_T("va+vb"), v, false);

	v.At(0) = (float_type)-1.0;
	v.At(1) = (float_type)-2.0;
	v.At(2) = (float_type)-3.0;
	iNumErr += EqnTest(_T("-va"), v, true);

	iNumErr += EqnTest(_T("sizeof(va+vb)"), 3.0, true);
	iNumErr += EqnTest(_T("sizeof(va-vb)"), 3.0, true);

	iNumErr += EqnTest(_T("vb(va(1))"), 4.0, true);
	iNumErr += EqnTest(_T("m1(1,1)+m1(2,2)+m1(3,3)"), 3.0, true);
	iNumErr += EqnTest(_T("vb(m1(1,1))"), 4.0, true);

	iNumErr += EqnTest(_T("m1(1,1)=2"), 2.0, true);
	iNumErr += EqnTest(_T("m1(2,2)=2"), 2.0, true);
	iNumErr += EqnTest(_T("m1(3,3)=2"), 2.0, true);
	iNumErr += EqnTest(_T("va(1)=12.3"), (float_type)12.3, true);
	iNumErr += EqnTest(_T("va(2)=12.3"), (float_type)12.3, true);
	iNumErr += EqnTest(_T("va(3)=12.3"), (float_type)12.3, true);

	iNumErr += EqnTest(_T("va(1)"), 1.0, true);
	iNumErr += EqnTest(_T("va(2)"), 2.0, true);
	iNumErr += EqnTest(_T("va(3)"), 3.0, true);
	iNumErr += EqnTest(_T("(va(3))"), 3.0, true);
	iNumErr += EqnTest(_T("va(a)"), 1.0, true);
	iNumErr += EqnTest(_T("(va(a))"), 1.0, true);
	iNumErr += EqnTest(_T("va(b)"), 2.0, true);
	iNumErr += EqnTest(_T("va((3))"), 3.0, true);
	iNumErr += EqnTest(_T("va(-(-3))"), 3.0, true);
	iNumErr += EqnTest(_T("(va((3)))"), 3.0, true);
	iNumErr += EqnTest(_T("(va(-(-3)))"), 3.0, true);
	iNumErr += EqnTest(_T("va(1+1)"), 2.0, true);
	iNumErr += EqnTest(_T("va((int)sin(8)+1)"), 1.0, true);

	iNumErr += EqnTest(_T("va(3)+4"), 7.0, true);
	iNumErr += EqnTest(_T("4+va(3)"), 7.0, true);
	iNumErr += EqnTest(_T("va(3)*4"), 12.0, true);
	iNumErr += EqnTest(_T("4*va(3)"), 12.0, true);
	iNumErr += EqnTest(_T("va(3)+a"), 4.0, true);
	iNumErr += EqnTest(_T("a+va(3)"), 4.0, true);
	iNumErr += EqnTest(_T("va(3)*b"), 6.0, true);
	iNumErr += EqnTest(_T("b*va(3)"), 6.0, true);

	// Issue 68 (and related issues):
	iNumErr += EqnTest(_T("(abs(-3)+2)>=min(6,5)"), true, true);
	iNumErr += EqnTest(_T("(abs(-3))>abs(2)"), true, true);
	iNumErr += EqnTest(_T("min(1,2,-3)>-4"), true, true);
	iNumErr += EqnTest(_T("(abs(-3))>-2"), true, true);
	iNumErr += EqnTest(_T("abs(-3)>abs(2)"), true, true);

	// Issue 42:
	// https://code.google.com/p/muparserx/issues/detail?id=42
	v.At(0) = (float_type)1.0;
	v.At(1) = (float_type)0.0;
	v.At(2) = (float_type)0.0;
	iNumErr += EqnTest(_T("[1,0,0]'"), v, true);
	iNumErr += EqnTest(_T("[(1),0,0]'"), v, true);

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestMatrixSyntax()
{
	int iNumErr = 0;
	*m_stream << _T("testing matrix syntax...");
	m_bMatlabIndex = true;

	Value size_1x2(1, 2, 1.0);
	size_1x2.At(0, 1) = (float_type)2.0;

	Value row(1, 3, 0.0), col(3, 0.0), m(2, 2, 0.0), wide(2, 4, 0.0), tall(4, 2, 0.0);
	for (int i = 0; i < 3; ++i)
	{
		row.At(0, i) = (float_type)(i + 1);
		col.At(i) = (float_type)(i + 1);
	}

	for (int y = 0; y < 2; ++y)
	{
		for (int x = 0; x < 2; ++x)
		{
			float_type v = (float_type)(2 * y + x + 1);
			m.At(y, x) = v;
			wide.At(y, x) = v;
			wide.At(y, x + 2) = v;
			tall.At(y, x) = v;
			tall.At(y + 2, x) = v;
		}
	}

	// matrix literals
	iNumErr += EqnTest(_T("[1,2,3]"), row, true);
	iNumErr += EqnTest(_T("[1;2;3]"), col, true);
	iNumErr += EqnTest(_T("[1;2;3]"), row, false);
	iNumErr += EqnTest(_T("[1,2;3,4]"), m, true);
	iNumErr += EqnTest(_T("[1,2;3,5]"), m, false);
	iNumErr += EqnTest(_T(" [ a , b ; c , 4 ] "), m, true);
	iNumErr += EqnTest(_T("[1,2;3,4]'"), m, false);
	iNumErr += EqnTest(_T("[1,3;2,4]'"), m, true);
	iNumErr += EqnTest(_T("[a>b ? 5 : 1, max(1,2); sum(1,2), 4]"), m, true);

	// concatenation
	iNumErr += EqnTest(_T("[[1,2],3]"), row, true);
	iNumErr += EqnTest(_T("[[1,2];[3,4]]"), m, true);
	iNumErr += EqnTest(_T("[[1;3],[2;4]]"), m, true);
	iNumErr += EqnTest(_T("[[1,2;3,4],[1,2;3,4]]"), wide, true);
	iNumErr += EqnTest(_T("[[1,2;3,4];[1,2;3,4]]"), tall, true);
	iNumErr += EqnTest(_T("[va]"), col, true);
	iNumErr += ThrowTest(_T("[1,2;3]"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("[va,1]"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("[va;[1,2]]"), ecMATRIX_DIMENSION_MISMATCH);

	// matrices with a single element are scalars
	iNumErr += EqnTest(_T("[5]"), (float_type)5.0, true);
	iNumErr += EqnTest(_T("[[5]]+1"), (float_type)6.0, true);
	iNumErr += EqnTest(_T("[\"abc\"]"), _T("abc"), true);
	iNumErr += EqnTest(_T("eye(1)+1"), (float_type)2.0, true);
	iNumErr += EqnTest(_T("eye(1)==1"), true, true);

	// syntax errors
	iNumErr += ThrowTest(_T("[]"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("[1,]"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("[1,2;]"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("[1,2"), ecMISSING_SQR_BRACKET);
	iNumErr += ThrowTest(_T("[1,2\n3,4]"), ecMISSING_SQR_BRACKET);
	iNumErr += ThrowTest(_T("[1,2)"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("(1,2]"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("[;1]"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("[1;;2]"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("1;2"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("[max(1;2)]"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("{1,2,3}"), ecUNEXPECTED_CURLY_BRACKET);
	iNumErr += ThrowTest(_T("1+{1}"), ecUNEXPECTED_CURLY_BRACKET);
	iNumErr += ThrowTest(_T("m1[0,0]"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("va[0]"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("va'[0]"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("(va)[0]"), ecUNEXPECTED_SQR_BRACKET);
	iNumErr += ThrowTest(_T("[1,2][0]"), ecUNEXPECTED_SQR_BRACKET);

	// whitespace separates elements
	iNumErr += EqnTest(_T("[1 2 3]"), row, true);
	iNumErr += EqnTest(_T("[ 1  2   3 ]"), row, true);
	iNumErr += EqnTest(_T("[1 2;3 4]"), m, true);
	iNumErr += EqnTest(_T("[1 2 ; 3, 4]"), m, true);
	iNumErr += EqnTest(_T("[a b c]"), row, true);
	iNumErr += EqnTest(_T("[a +b +3]"), row, true);
	iNumErr += EqnTest(_T("[a (b) (int)3.1]"), row, true);
	iNumErr += EqnTest(_T("[a b' [3]]"), row, true);
	iNumErr += EqnTest(_T("[[1 2;3 4] [1 2;3 4]]"), wide, true);
	iNumErr += EqnTest(_T("[va(1) va(2) max(1, 3)]"), row, true);
	iNumErr += EqnTest(_T("[1 a+1 a + 2]"), row, true);
	iNumErr += EqnTest(_T("size([1 -2])"), size_1x2, true);
	iNumErr += EqnTest(_T("size([a -b])"), size_1x2, true);
	iNumErr += EqnTest(_T("size([a' -b'])"), size_1x2, true);
	iNumErr += EqnTest(_T("size([\"x\" \"y\"])"), size_1x2, true);
	iNumErr += EqnTest(_T("size([a .5])"), size_1x2, true);
	iNumErr += EqnTest(_T("[1 -2](2)"), (float_type)-2.0, true);
	iNumErr += EqnTest(_T("[a (1)](2)"), (float_type)1.0, true);
	iNumErr += EqnTest(_T("[a == 1]"), true, true);
	iNumErr += EqnTest(_T("[a ==1]"), true, true);
	iNumErr += EqnTest(_T("[true and false]"), false, true);
	iNumErr += EqnTest(_T("[true && false]"), false, true);
	iNumErr += EqnTest(_T("[a > b ? 1 : 2]"), (float_type)2.0, true);
	iNumErr += EqnTest(_T("[a - -b]"), (float_type)3.0, true);
	iNumErr += EqnTest(_T("[va ; 4](4)"), (float_type)4.0, true);

	// whitespace not separating elements
	iNumErr += EqnTest(_T("[1-2]"), (float_type)-1.0, true);
	iNumErr += EqnTest(_T("[1 - 2]"), (float_type)-1.0, true);
	iNumErr += EqnTest(_T("[1- 2]"), (float_type)-1.0, true);
	iNumErr += EqnTest(_T("[(1 -2)]"), (float_type)-1.0, true);
	iNumErr += EqnTest(_T("[max(1 -2, 0)]"), (float_type)0.0, true);
	iNumErr += EqnTest(_T("[1 *2]"), (float_type)2.0, true);
	iNumErr += EqnTest(_T("[-1, -2, 0]"), Value(1, 3, 0.0), false);
	iNumErr += EqnTest(_T("[ -1, +2, -3]"), row, false);
	iNumErr += EqnTest(_T("1 -2"), (float_type)-1.0, true);
	iNumErr += EqnTest(_T("va (1)"), (float_type)1.0, true);
	iNumErr += ThrowTest(_T("(1 2)"), ecUNEXPECTED_VAL);
	iNumErr += ThrowTest(_T("[(1 2)]"), ecUNEXPECTED_VAL);
	iNumErr += ThrowTest(_T("[1 2;3]"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("[sin (1)]"), ecUNEXPECTED_PARENS);
	iNumErr += ThrowTest(_T("[va ']"), ecUNEXPECTED_OPERATOR);

	// index operator
	iNumErr += EqnTest(_T("m2(1,1)"), (float_type)1.0, true);
	iNumErr += EqnTest(_T("m2(2,3)"), (float_type)6.0, true);
	iNumErr += EqnTest(_T("m2'(2,3)"), (float_type)8.0, true);
	iNumErr += EqnTest(_T("(m2')(2,3)"), (float_type)8.0, true);
	iNumErr += EqnTest(_T("[1,2,3](2)"), (float_type)2.0, true);
	iNumErr += EqnTest(_T("[1,2;3,4](2,1)"), (float_type)3.0, true);
	iNumErr += EqnTest(_T("a(1)"), (float_type)1.0, true);
	iNumErr += EqnTest(_T("m2(1,2)=7"), (float_type)7.0, true);
	iNumErr += ThrowTest(_T("m2(0,1)"), ecINDEX_OUT_OF_BOUNDS);
	iNumErr += ThrowTest(_T("m2(1,0)"), ecINDEX_OUT_OF_BOUNDS);
	iNumErr += ThrowTest(_T("m2(1,4)"), ecINDEX_OUT_OF_BOUNDS);
	iNumErr += ThrowTest(_T("m2(1,4)=1"), ecINDEX_OUT_OF_BOUNDS);
	iNumErr += ThrowTest(_T("m2(1,1)=[1,2,3]"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("5(1)"), ecUNEXPECTED_PARENS);

	// reserved name, name conflicts and misspelled functions
	iNumErr += ThrowTest(_T("end"), ecUNASSIGNABLE_TOKEN);
	iNumErr += ThrowTest(_T("max(end)"), ecUNASSIGNABLE_TOKEN);
	for (int i = 0; i < 6; ++i)
	{
		EErrorCodes expected = ecUNASSIGNABLE_TOKEN;
		ErrorContext err;
		Value v((float_type)1.0);
		ParserX p;
		p.EnableAutoCreateVar(true);
		ParserTester::c_iCount++;

		try
		{
			switch (i)
			{
			case 0: expected = ecINVALID_NAME; p.DefineVar(_T("end"), Variable(&v)); break;
			case 1: expected = ecINVALID_NAME; p.DefineConst(_T("end"), v); break;
			case 2: p.SetExpr(_T("end=1")); p.Eval(); break;
			case 3: p.SetExpr(_T("sinn(1)")); p.Eval(); break;
			case 4: p.SetExpr(_T("sinn(1)")); p.GetExprVar(); break;
			case 5: expected = ecFUNOPRT_DEFINED; p.DefineVar(_T("first"), Variable(&v)); p.DefineFun(new FunTestFirst); break;
			}
		}
		catch (ParserError &e)
		{
			err.Errc = e.GetCode();
		}

		if (err.Errc != expected)
		{
			*m_stream << _T("\n  name check ") << i << _T(" failed");
			iNumErr++;
		}
	}

	// The output can be used as input
	const char_type *szOut[] = { _T("[1, 2; 3, 4]"), _T("[1, 2, 3]"), _T("[1; 2; 3]"), _T("[true; \"a\"]") };
	for (const char_type *sz : szOut)
	{
		ParserX p;
		p.SetExpr(sz);
		ParserTester::c_iCount++;
		if (p.Eval().ToString() != sz)
		{
			*m_stream << _T("\n  ") << sz << _T(" is printed as ") << p.Eval().ToString();
			iNumErr++;
		}
	}

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestMultiAssign()
{
	int iNumErr = 0;
	*m_stream << _T("testing multiple assignment...");

	// The result is the first value
	iNumErr += EqnTest(_T("[a,b]=multiret(5)"), (float_type)5.0, true);
	iNumErr += EqnTest(_T("[a]=multiret(5)"), (float_type)5.0, true);
	iNumErr += EqnTest(_T("[a b , c  d ]=multiret(5)\na*1000+b*100+c*10+d"), (float_type)5678.0, true);
	iNumErr += EqnTest(_T("[a,b,c,d]=multiret(5)\na*1000+b*100+c*10+d"), (float_type)5678.0, true);
	iNumErr += EqnTest(_T(" [ a , b ] = multiret( 5 ) \n a*10+b"), (float_type)56.0, true);
	iNumErr += EqnTest(_T("[a,b]=(multiret(5))\na*10+b"), (float_type)56.0, true);
	iNumErr += EqnTest(_T("[a,a]=multiret(5)\na"), (float_type)6.0, true);
	iNumErr += EqnTest(_T("[va,a]=multiret(5)\nva*10+a"), (float_type)56.0, true);
	iNumErr += EqnTest(_T("c=1\n[a,b]=multiret(c)\n[c,d]=multiret(b)\na*1000+b*100+c*10+d"), (float_type)1223.0, true);
	// arguments are evaluated before the assignment (a=1, b=2)
	iNumErr += EqnTest(_T("[b,a]=multiret(a)\nb*10+a"), (float_type)12.0, true, -1, true);

	// size depends on the number of targets
	Value sz(1, 2, 0.0);
	sz.At(0, 0) = (float_type)2.0;
	sz.At(0, 1) = (float_type)3.0;
	iNumErr += EqnTest(_T("size([1,2,3;4,5,6])"), sz, true);
	iNumErr += EqnTest(_T("[a]=size([1,2,3;4,5,6])"), sz, true);
	iNumErr += EqnTest(_T("[a,b]=size([1,2,3;4,5,6])\na*10+b"), (float_type)23.0, true);

	// A matrix literal followed by a comparison
	iNumErr += EqnTest(_T("[1,2][0]==1"), true, true);

	iNumErr += ThrowTest(_T("[a,b,c]=size(m1)"), ecMULTI_ASSIGN);
	iNumErr += ThrowTest(_T("[a,b]=sin(1)"), ecMULTI_ASSIGN);
	iNumErr += ThrowTest(_T("[a,b]=size(m1)+1"), ecMULTI_ASSIGN);
	iNumErr += ThrowTest(_T("[a,b]=1+size(m1)"), ecMULTI_ASSIGN);
	iNumErr += ThrowTest(_T("[a,b]=-size(m1)"), ecMULTI_ASSIGN);
	iNumErr += ThrowTest(_T("[a,b]=true ? size(m1) : size(m2)"), ecMULTI_ASSIGN);
	iNumErr += ThrowTest(_T("[a,b]=[1,2]"), ecMULTI_ASSIGN);
	iNumErr += ThrowTest(_T("[a,b]=c"), ecMULTI_ASSIGN);
	iNumErr += ThrowTest(_T("[a,b]=c=size(m1)"), ecMULTI_ASSIGN);
	iNumErr += ThrowTest(_T("[a,b]="), ecUNEXPECTED_EOF);
	iNumErr += ThrowTest(_T("[a,1]=size(m1)"), ecASSIGNEMENT_TO_VALUE);
	iNumErr += ThrowTest(_T("[a,m1(1,1)]=size(m1)"), ecASSIGNEMENT_TO_VALUE);
	iNumErr += ThrowTest(_T("[a;b]=size(m1)"), ecASSIGNEMENT_TO_VALUE);
	iNumErr += ThrowTest(_T("[a,sin]=size(m1)"), ecASSIGNEMENT_TO_VALUE);
	iNumErr += ThrowTest(_T("[a,x]=size(m1)"), ecASSIGNEMENT_TO_VALUE);
	iNumErr += ThrowTest(_T("[]=size(m1)"), ecASSIGNEMENT_TO_VALUE);

	// Unknown targets are created on demand
	ParserX p;
	p.EnableAutoCreateVar(true);
	p.SetExpr(_T("[rows,cols]=size([1,2,3])\nrows*10+cols"));
	ParserTester::c_iCount++;
	if (p.GetExprVar().size() != 2 || p.Eval().GetFloat() != 13)
	{
		*m_stream << _T("\n  creation of target variables failed");
		iNumErr++;
	}

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
/** \brief Check if two expressions yield the same result, both in the complex and the non-complex package. */
int ParserTester::PairTest(const string_type &a_str, const string_type &a_expected)
{
	int iNumErr = 0;
	for (unsigned package : { pckALL_COMPLEX, pckALL_NON_COMPLEX })
	{
		ParserX p(package);
		if (m_bMatlabIndex)
			p.SetIndexStyle(idxPARENTHESES, 1);
		Value a((float_type)1), b((float_type)2), c((float_type)3), va(3, 0.0), vb(3, 0.0), m2(3, 3, 0.0), m3(2, 2, 0.0);
		for (int i = 0; i < 9; ++i)
			m2.At(i / 3, i % 3) = (float_type)(i + 1);
		for (int i = 0; i < 3; ++i)
		{
			va.At(i) = (float_type)(i + 1);
			vb.At(i) = (float_type)(4 - i);
		}
		for (int i = 0; i < 4; ++i)
			m3.At(i / 2, i % 2) = (float_type)(i + 1);

		p.DefineVar(_T("a"), Variable(&a));
		p.DefineVar(_T("b"), Variable(&b));
		p.DefineVar(_T("c"), Variable(&c));
		p.DefineVar(_T("va"), Variable(&va));
		p.DefineVar(_T("vb"), Variable(&vb));
		p.DefineVar(_T("m2"), Variable(&m2));
		p.DefineVar(_T("m3"), Variable(&m3));

		ParserTester::c_iCount++;
		try
		{
			// Evaluate twice, the second time from bytecode
			p.SetExpr(a_expected);
			Value expected = p.Eval();
			p.SetExpr(a_str);
			Value v1 = p.Eval(), v2 = p.Eval();
			if (v1 != expected || v2 != expected)
			{
				*m_stream << _T("\n  ") << a_str << _T(" : ") << v1.ToString() << _T("  Expected: ") << expected.ToString();
				iNumErr++;
			}
		}
		catch (ParserError &e)
		{
			*m_stream << _T("\n  ") << a_str << _T(" : ") << e.GetMsg();
			iNumErr++;
		}
	}

	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestElementwise()
{
	int iNumErr = 0;
	*m_stream << _T("testing element-wise operations...");
	m_bMatlabIndex = true;

	// Expressions yielding the same result. (m3 = [1 2;3 4], va = [1;2;3], vb = [4;3;2])
	const char_type *szPairs[][2] = {
		// + - * and signs use all columns
		{ _T("-m3"), _T("[-1 -2;-3 -4]") },
		{ _T("+m3"), _T("m3") },
		{ _T("-(1:3)"), _T("[-1 -2 -3]") },
		{ _T("m3+m3"), _T("[2 4;6 8]") },
		{ _T("m3-m3'"), _T("[0 -1;1 0]") },
		{ _T("m3*m3"), _T("[7 10;15 22]") },
		{ _T("m3*[1;2]"), _T("[5;11]") },
		{ _T("[1 2]*m3"), _T("[7 10]") },
		{ _T("va'*vb"), _T("16") },
		{ _T("va*vb'"), _T("[4 3 2;8 6 4;12 9 6]") },
		{ _T("2*m3"), _T("[2 4;6 8]") },
		{ _T("m3*2"), _T("[2 4;6 8]") },
		// matrix and scalar
		{ _T("m3+1"), _T("[2 3;4 5]") },
		{ _T("1+m3"), _T("[2 3;4 5]") },
		{ _T("m3-1"), _T("[0 1;2 3]") },
		{ _T("1-m3"), _T("[0 -1;-2 -3]") },
		{ _T("m3/2"), _T("[0.5 1;1.5 2]") },
		{ _T("10+2*va"), _T("[12;14;16]") },
		{ _T("(1:3)+a"), _T("[2 3 4]") },
		{ _T("(va-b)/b"), _T("[-0.5;0;0.5]") },
		// matrix power
		{ _T("m3^2"), _T("m3*m3") },
		{ _T("m3^1"), _T("m3") },
		{ _T("m3^0"), _T("eye(2)") },
		{ _T("m3^3"), _T("[37 54;81 118]") },
		{ _T("[1 1;1 0]^10"), _T("[89 55;55 34]") },
		{ _T("[1 1;0 1]^1000000"), _T("[1 1000000;0 1]") },
		{ _T("m2^2"), _T("m2*m2") },
		{ _T("m3^2.^2"), _T("m3^4") },
		{ _T("m3^2*2"), _T("[14 20;30 44]") },
		{ _T("-m3^2"), _T("[-7 -10;-15 -22]") },
		{ _T("m3'^2"), _T("(m3^2)'") },
		{ _T("m3"), _T("[1 2;3 4]") },
		// transpose
		{ _T("m3.'"), _T("[1 3;2 4]") },
		{ _T("m3.'*m3"), _T("m3'*m3") },
		{ _T("m3'.*m3"), _T("[1 6;6 16]") },
		{ _T("m3.'.*m3"), _T("[1 6;6 16]") },
		{ _T("m3.^2.'"), _T("m3.^2") },
		{ _T("[va.' 4]"), _T("[1 2 3 4]") },
		{ _T("a.'+a'"), _T("2") },
		// element-wise operators
		{ _T("m3.*m3"), _T("[1 4;9 16]") },
		{ _T("m3 .* m3"), _T("[1 4;9 16]") },
		{ _T("m3./m3"), _T("ones(2,2)") },
		{ _T("m3.^2"), _T("[1 4;9 16]") },
		{ _T("m3.^m3"), _T("[1 4;27 256]") },
		{ _T("m3./2"), _T("[0.5 1;1.5 2]") },
		{ _T("(1:3).*(4:6)"), _T("[4 10 18]") },
		{ _T("va.*vb"), _T("[4;6;6]") },
		{ _T("3.*4"), _T("12") },
		{ _T("a+b.*c"), _T("7") },
		{ _T("b.*c.^2"), _T("18") },
		{ _T("-va.^2"), _T("[-1;-4;-9]") },
		{ _T("va.*[2;2;2](1)"), _T("[2;4;6]") },
		// the dot is part of the operator, not of the number
		{ _T("2.*m3"), _T("[2 4;6 8]") },
		{ _T("12./m3"), _T("[12 6;4 3]") },
		{ _T("2.^m3"), _T("[2 4;8 16]") },
		{ _T("2.0*m3"), _T("[2 4;6 8]") },
		{ _T("2.5.*m3"), _T("[2.5 5;7.5 10]") },
		{ _T("m3*2.*m3"), _T("[2 8;18 32]") },
		{ _T("1./4"), _T("0.25") },
		{ _T("2.+1"), _T("3") },
		{ _T("1.e1.*2"), _T("20") },
		// whitespace in matrix literals
		{ _T("[a .*b]"), _T("2") },
		{ _T("[a .* b]"), _T("2") },
		{ _T("[a .5]"), _T("[1 0.5]") },
		{ _T("[va.*vb va]"), _T("[4 1;6 2;6 3]") },
		// comparison
		{ _T("va==vb"), _T("[false;false;false]") },
		{ _T("va!=vb"), _T("[true;true;true]") },
		{ _T("m3==m3"), _T("[true true;true true]") },
		{ _T("m3==2"), _T("[false true;false false]") },
		{ _T("2==m3"), _T("[false true;false false]") },
		{ _T("va<vb"), _T("[true;true;false]") },
		{ _T("va>vb"), _T("[false;false;true]") },
		{ _T("va<=2"), _T("[true;true;false]") },
		{ _T("va>=2"), _T("[false;true;true]") },
		{ _T("1:3==2"), _T("[false true false]") },
		{ _T("[\"a\" \"b\"]==\"b\""), _T("[false true]") },
		// functions
		{ _T("sin(m3)"), _T("[sin(1) sin(2);sin(3) sin(4)]") },
		{ _T("cos(va)"), _T("[cos(1);cos(2);cos(3)]") },
		{ _T("tan(va)"), _T("[tan(1);tan(2);tan(3)]") },
		{ _T("sinh(va)"), _T("[sinh(1);sinh(2);sinh(3)]") },
		{ _T("cosh(va)"), _T("[cosh(1);cosh(2);cosh(3)]") },
		{ _T("tanh(va)"), _T("[tanh(1);tanh(2);tanh(3)]") },
		{ _T("exp(0:1)"), _T("[exp(0) exp(1)]") },
		{ _T("ln(va)"), _T("[ln(1);ln(2);ln(3)]") },
		{ _T("log(va)"), _T("[log(1);log(2);log(3)]") },
		{ _T("log2(va)"), _T("[log2(1);log2(2);log2(3)]") },
		{ _T("log10(va)"), _T("[log10(1);log10(2);log10(3)]") },
		{ _T("sqrt([1 4 9])"), _T("[1 2 3]") },
		{ _T("abs([-1 2;3 -4])"), _T("m3") },
		{ _T("sqrt(va.^2)"), _T("va") },
	};

	for (const auto &sz : szPairs)
		iNumErr += PairTest(sz[0], sz[1]);

	// complex numbers
	iNumErr += EqnTest(_T("real([1+2i 3])(1)"), (float_type)1.0, true);
	iNumErr += EqnTest(_T("imag([1+2i 3])(1)"), (float_type)2.0, true);
	iNumErr += EqnTest(_T("conj([1+2i 3])(1)"), cmplx_type(1, -2), true);
	iNumErr += EqnTest(_T("arg([1 1i])(1)"), (float_type)0.0, true);
	iNumErr += EqnTest(_T("sqrt([-4 4])(1)"), cmplx_type(0, 2), true);
	iNumErr += EqnTest(_T("sqrt(-[4 4])(1)"), cmplx_type(0, 2), true);
	iNumErr += EqnTest(_T("([1 2]+1i)(1)"), cmplx_type(1, 1), true);
	iNumErr += EqnTest(_T("([2 4]/1i)(1)"), cmplx_type(0, -2), true);
	iNumErr += EqnTest(_T("(-[1+2i 3])(1)"), cmplx_type(-1, -2), true);

	iNumErr += EqnTest(_T("([1+2i 3]')(1)"), cmplx_type(1, -2), true);
	iNumErr += EqnTest(_T("([1+2i 3].')(1)"), cmplx_type(1, 2), true);
	iNumErr += EqnTest(_T("size([1+2i 3]')(1)"), (float_type)2.0, true);
	iNumErr += EqnTest(_T("[1+2i 3]*[1+2i 3]'"), (float_type)14.0, true);
	iNumErr += EqnTest(_T("ca'"), cmplx_type(1, -1), true);
	iNumErr += EqnTest(_T("ca.'"), cmplx_type(1, 1), true);
	iNumErr += EqnTest(_T("ca'\nca"), cmplx_type(1, 1), true);
	iNumErr += EqnTest(_T("sqrt([-4 4]')(1)"), cmplx_type(0, 2), true);  // no negative zero
	iNumErr += EqnTest(_T("sqrt((-4)')"), cmplx_type(0, 2), true);
	iNumErr += ThrowTest(_T("[va .']"), ecUNEXPECTED_OPERATOR);
	iNumErr += EqnTest(_T("([0 1i;1i 0]^2)(1)"), (float_type)-1.0, true);
	iNumErr += ThrowTest(_T("va^2"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("m1^0.5"), ecEVAL);

	// The arguments must not be changed
	iNumErr += EqnTest(_T("sin(va)\nva.*va\n-va\nva==va\nva(3)"), (float_type)3.0, true);

	iNumErr += ThrowTest(_T("va.*m1"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("va==m1"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("va.*[1 2 3]"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("va.*\"a\""), ecEVAL);
	iNumErr += ThrowTest(_T(".*va"), ecUNEXPECTED_OPERATOR);
	iNumErr += ThrowTest(_T("va.*"), ecUNEXPECTED_EOF);

	// Only defined for scalars, unlike the element-wise operators.
	for (unsigned package : { pckALL_COMPLEX, pckALL_NON_COMPLEX })
	{
		for (const char_type *szExpr : { _T("x^1.5"), _T("x^(-1)"), _T("x^x"), _T("2^x"), _T("(-2)^x"), _T("2/x"), _T("x/x"),
			_T("pow(x,2)"), _T("pow(2,x)"), _T("x+=x"), _T("x+=1"), _T("x*=2"), _T("x/=2"), _T("x&1"), _T("x<<1"), _T("x&&true"), 
			_T("x ? 1 : 2"), _T("(int)x"), _T("x!"), _T("norm(x)") })
		{
			ParserX p(package);
			if (m_bMatlabIndex)
				p.SetIndexStyle(idxPARENTHESES, 1);
			Value x(2, 2, 1.0);
			p.DefineVar(_T("x"), Variable(&x));
			p.SetExpr(szExpr);
			ParserTester::c_iCount++;
			try
			{
				string_type sRes = p.Eval().ToString();
				*m_stream << _T("\n  Expression failed: ") << szExpr << _T(" : ") << sRes << _T(" (no exception raised)");
				iNumErr++;
			}
			catch (ParserError &)
			{}
		}
	}

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestVectorFun()
{
	int iNumErr = 0;
	*m_stream << _T("testing functions with multiple return values...");
	m_bMatlabIndex = true;

	// (va = [1;2;3], vb = [4;3;2])
	const char_type *szPairs[][2] = {
		{ _T("max(vb)"), _T("4") },
		{ _T("max(vb')"), _T("4") },
		{ _T("min(vb)"), _T("2") },
		{ _T("max(1:3)+1"), _T("4") },
		{ _T("max(-1e31,-1e32)"), _T("-1e31") },
		{ _T("min(1e31,1e32)"), _T("1e31") },
		{ _T("max(5)"), _T("5") },
		{ _T("sum(vb)"), _T("9") },
		{ _T("sum(1:4)"), _T("10") },
		{ _T("sum(va.*vb)"), _T("16") },
		{ _T("sum(5)"), _T("5") },
		{ _T("sum(1,2,3)"), _T("6") },
		{ _T("sort(vb)"), _T("[2;3;4]") },
		{ _T("sort(vb')"), _T("[2 3 4]") },
		{ _T("sort([3 1 2 1])"), _T("[1 1 2 3]") },
		{ _T("sort(5)"), _T("5") },
		{ _T("vb"), _T("[4;3;2]") },
		{ _T("gcd(12,18)"), _T("6") },
		{ _T("gcd(0,0)"), _T("0") },
		{ _T("gcd(0,-5)"), _T("5") },
		{ _T("gcd(-4,6)"), _T("2") },
		{ _T("gcd(7,1)"), _T("1") },
		{ _T("cart2pol(1,0)"), _T("0") },
		{ _T("pol2cart(0,2)"), _T("2") },
	};

	for (const auto &sz : szPairs)
		iNumErr += PairTest(sz[0], sz[1]);

	iNumErr += EqnTest(_T("[a,b]=max([3 9 9 1])\na*10+b"), (float_type)92.0, true);
	iNumErr += EqnTest(_T("[a,b]=min([3 1 9 1])\na*10+b"), (float_type)12.0, true);
	iNumErr += EqnTest(_T("[a,b]=max(3,9,4)\na*10+b"), (float_type)92.0, true);
	iNumErr += EqnTest(_T("[a,b]=max(7)\na*10+b"), (float_type)71.0, true);
	iNumErr += EqnTest(_T("[a,b]=sort([30 10 20 10])\na(4)+b(1)*1000+b(2)*100"), (float_type)2430.0, true);
	iNumErr += EqnTest(_T("[a,b]=sort([3;1])\n[c,d]=size(b)\nc*10+d"), (float_type)21.0, true);
	iNumErr += EqnTest(_T("[a,b]=sort(vb)\nvb(1)*10+a(1)"), (float_type)42.0, true);
	iNumErr += EqnTest(_T("[a,b,c]=gcd(12,18)\na*100+b*10+c"), (float_type)591.0, true);
	iNumErr += EqnTest(_T("[a,b,c]=gcd(240,-46)\na-(240*b-46*c)"), (float_type)0.0, true);
	iNumErr += EqnTest(_T("[a,b,c]=gcd(0,-5)\na+5*c"), (float_type)0.0, true);
	iNumErr += EqnTest(_T("[a,b]=cart2pol(3,4)\nb"), (float_type)5.0, true);
	iNumErr += EqnTest(_T("[a,b]=cart2pol(-1,0)\na"), (float_type)MUP_CONST_PI, true);
	iNumErr += EqnTest(_T("[a,b]=pol2cart(pi/2,2)\nb"), (float_type)2.0, true);

	iNumErr += ThrowTest(_T("max(m1)"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("min(m1)"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("sum(m1)"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("sum(va,3)"), ecEVAL);
	iNumErr += ThrowTest(_T("sum([1 2i])"), ecEVAL);
	iNumErr += ThrowTest(_T("sort(m1)"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("max(va,3)"), ecEVAL);
	iNumErr += ThrowTest(_T("max([1 2i])"), ecEVAL);
	iNumErr += ThrowTest(_T("sort([\"a\" \"b\"])"), ecEVAL);
	iNumErr += ThrowTest(_T("gcd(1.5,2)"), ecEVAL);
	iNumErr += ThrowTest(_T("gcd(va,2)"), ecEVAL);
	iNumErr += ThrowTest(_T("cart2pol(va,1)"), ecEVAL);
	iNumErr += ThrowTest(_T("[a,b,c]=max(1,2)"), ecMULTI_ASSIGN);

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestLogic()
{
	int iNumErr = 0;
	*m_stream << _T("testing logical operations...");
	m_bMatlabIndex = true;

	// (a=1, b=2, c=3, m3 = [1 2;3 4], va = [1;2;3], vb = [4;3;2])
	const char_type *szPairs[][2] = {
		// not
		{ _T("~true"), _T("false") },
		{ _T("~(a>b)"), _T("true") },
		{ _T("~true==false"), _T("true") },
		{ _T("~(va>1)"), _T("[true;false;false]") },
		{ _T("true && ~false"), _T("true") },
		{ _T("true&~false"), _T("true") },
		{ _T("~(a>b) ? 1 : 2"), _T("1") },
		{ _T("[true ~true]"), _T("[true false]") },
		// not equal
		{ _T("a~=b"), _T("true") },
		{ _T("a ~= a"), _T("false") },
		{ _T("[a ~=b]"), _T("true") },
		{ _T("[a ~= b]"), _T("true") },
		{ _T("va~=2"), _T("[true;false;true]") },
		{ _T("a~=~true"), _T("a!=false") },
		// and, or
		{ _T("true&true"), _T("true") },
		{ _T("true&false"), _T("false") },
		{ _T("false|true"), _T("true") },
		{ _T("false|false"), _T("false") },
		{ _T("a<b & b<c"), _T("true") },
		{ _T("a>b | b<c"), _T("true") },
		{ _T("va>1 & va<3"), _T("[false;true;false]") },
		{ _T("va<2 | va>2"), _T("[true;false;true]") },
		{ _T("va>1 & true"), _T("[false;true;true]") },
		{ _T("6&3"), _T("2") },
		{ _T("6|3"), _T("7") },
		// selecting elements with a condition
		{ _T("va(va>1)"), _T("[2;3]") },
		{ _T("va'(va'>1)"), _T("[2 3]") },
		{ _T("va'(va>1)"), _T("[2 3]") },
		{ _T("va(va>2)"), _T("3") },
		{ _T("vb(va>1 & va<3)"), _T("3") },
		{ _T("m3(m3>1)"), _T("[3;2;4]") },
		{ _T("m3([true true;true true])"), _T("[1;3;2;4]") },
		{ _T("m3([true false true false])"), _T("[1 2]") },
		{ _T("m3([false true],:)"), _T("[3 4]") },
		{ _T("m3(:,[true false])"), _T("[1;3]") },
		{ _T("m3(m3(:,1)>1,2)"), _T("4") },
		{ _T("a(a<2)"), _T("1") },
		// functions
		{ _T("any(va>2)"), _T("true") },
		{ _T("any(va>3)"), _T("false") },
		{ _T("all(va>0)"), _T("true") },
		{ _T("all(va>1)"), _T("false") },
		{ _T("any(a<b)"), _T("true") },
		{ _T("all(a>b)"), _T("false") },
		{ _T("all(va==va) ? 1 : 2"), _T("1") },
		{ _T("sum(va>1)"), _T("2") },
		{ _T("sum(va>3)"), _T("0") },
		{ _T("sum(va(va>1))"), _T("5") },
	};

	for (const auto &sz : szPairs)
		iNumErr += PairTest(sz[0], sz[1]);

	iNumErr += ThrowTest(_T("va(va>3)"), ecEMPTY_MATRIX);
	iNumErr += ThrowTest(_T("a(a>2)"), ecEMPTY_MATRIX);
	iNumErr += ThrowTest(_T("va([true false])"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("va([true;1;false])"), ecINDEX_OUT_OF_BOUNDS);
	iNumErr += ThrowTest(_T("va(true)"), ecTYPE_CONFLICT_IDX);
	iNumErr += ThrowTest(_T("~1"), ecEVAL);
	iNumErr += ThrowTest(_T("~va"), ecEVAL);
	iNumErr += ThrowTest(_T("true&1"), ecEVAL);
	iNumErr += ThrowTest(_T("va&va"), ecEVAL);
	iNumErr += ThrowTest(_T("va|1"), ecEVAL);
	iNumErr += ThrowTest(_T("(va>1)&1"), ecEVAL);
	iNumErr += ThrowTest(_T("(va>1)&[true true]"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("any(1)"), ecEVAL);
	iNumErr += ThrowTest(_T("all(m1==m1)"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("a~b"), ecUNEXPECTED_OPERATOR);
	iNumErr += ThrowTest(_T("~=a"), ecUNEXPECTED_OPERATOR);

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestLinAlg()
{
	int iNumErr = 0;
	*m_stream << _T("testing linear algebra...");
	m_bMatlabIndex = true;

	// (a=1, b=2, c=3, m3 = [1 2;3 4], va = [1;2;3], vb = [4;3;2])
	const char_type *szPairs[][2] = {
		// square systems
		{ _T("[2 0;0 4]\\[2;8]"), _T("[1;2]") },
		{ _T("[0 1;1 0]\\[5;6]"), _T("[6;5]") },
		{ _T("[-2 0;0 -4]\\[2 0;0 4]"), _T("[-1 0;0 -1]") },
		{ _T("all(abs(m3*(m3\\[5;6])-[5;6])<1e-12)"), _T("true") },
		{ _T("all(abs([0 2 1;1 1 0;3 0 1]*([0 2 1;1 1 0;3 0 1]\\va)-va)<1e-12)"), _T("true") },
		{ _T("all(abs([1e-20 1;1 1]\\[1;2]-[1;1])<1e-12)"), _T("true") },
		{ _T("size(m3\\[1 2 3;4 5 6])"), _T("[2 3]") },
		// least squares, line through three points
		{ _T("all(abs([1 1;1 2;1 3]\\[1;2;3]-[0;1])<1e-12)"), _T("true") },
		{ _T("all(abs([1 1;1 2;1 3]\\[1;2;2]-[2/3;1/2])<1e-12)"), _T("true") },
		{ _T("abs(va\\va-1)<1e-12"), _T("true") },
		// less equations than unknowns
		{ _T("abs([1 2 3]*([1 2 3]\\6)-6)<1e-12"), _T("true") },
		// scalars, precedence
		{ _T("2\\6"), _T("3") },
		{ _T("2\\[2 4]"), _T("[1 2]") },
		{ _T("2\\6+1"), _T("4") },
		{ _T("2\\2*3"), _T("3") },
		{ _T("[b \\ 6]"), _T("3") },
		// inverse
		{ _T("inv([2 0;0 4])"), _T("[0.5 0;0 0.25]") },
		{ _T("inv(2)"), _T("0.5") },
		{ _T("all((abs(inv(m3)-[-2 1;1.5 -0.5])<1e-12)(:))"), _T("true") },
		{ _T("[2 0;0 4]^-1"), _T("[0.5 0;0 0.25]") },
		{ _T("[2 0;0 4]^-2"), _T("[0.25 0;0 0.0625]") },
		// determinant
		{ _T("det([2 0;0 4])"), _T("8") },
		{ _T("det([0 1;1 0])"), _T("-1") },
		{ _T("det([1 2;2 4])"), _T("0") },
		{ _T("det(5)"), _T("5") },
		{ _T("abs(det(m3)+2)<1e-12"), _T("true") },
	};

	for (const auto &sz : szPairs)
		iNumErr += PairTest(sz[0], sz[1]);

	iNumErr += EqnTest(_T("[2i 0;0 1]\\[2;1]"), Value(matrix_type(std::vector<Value>{ cmplx_type(0, -1), 1.0 })), true);
	iNumErr += EqnTest(_T("all(abs([1i 1;1 1]*([1i 1;1 1]\\[1;2i])-[1;2i])<1e-12)"), true, true);
	iNumErr += EqnTest(_T("abs([1;1i;2]\\[2i;-2;4i]-2i)<1e-12"), true, true);
	iNumErr += EqnTest(_T("abs(det([1i 1;1 1])-(1i-1))<1e-12"), true, true);

	iNumErr += ThrowTest(_T("[1 2;2 4]\\[1;2]"), ecSINGULAR_MATRIX);
	iNumErr += ThrowTest(_T("inv(m2)"), ecSINGULAR_MATRIX);
	iNumErr += ThrowTest(_T("m2^-1"), ecSINGULAR_MATRIX);
	iNumErr += ThrowTest(_T("inv(0)"), ecSINGULAR_MATRIX);
	iNumErr += ThrowTest(_T("[1 2;2 4;3 6]\\va"), ecSINGULAR_MATRIX);
	iNumErr += ThrowTest(_T("[0;0;0]\\va"), ecSINGULAR_MATRIX);
	iNumErr += ThrowTest(_T("m2\\[1 2 3]"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("inv(va)"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("det(va)"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("va^-1"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("inv(m1==m1)"), ecEVAL);
	iNumErr += ThrowTest(_T("inv(\"a\")"), ecEVAL);
	iNumErr += ThrowTest(_T("m1\\(va>1)"), ecEVAL);

	// Replacing the implementation
	class TestAlg : public ILinAlg
	{
	public:
		virtual void Solve(const DenseMatrix<float_type> &A, const DenseMatrix<float_type>&, DenseMatrix<float_type> &X) const override
		{
			// The data must be stored column by column
			for (int i = 0; i < X.GetRows() * X.GetCols(); ++i)
				X.Data()[i] = A.Data()[1];
		}
		virtual void Solve(const DenseMatrix<cmplx_type>&, const DenseMatrix<cmplx_type>&, DenseMatrix<cmplx_type>&) const override { throw SingularMatrixError(); }
		virtual float_type Det(const DenseMatrix<float_type>&) const override { return 42; }
		virtual cmplx_type Det(const DenseMatrix<cmplx_type>&) const override { return 43; }
	};

	auto Check = [&](ParserX &p, const char_type *szExpr, const Value &expected)
	{
		ParserTester::c_iCount++;
		try
		{
			if (szExpr)
				p.SetExpr(szExpr);

			Value v1 = p.Eval(), v2 = p.Eval();
			if (v1 == expected && v2 == expected)
				return;

			*m_stream << _T("\n  ") << p.GetExpr() << _T(" : ") << v1.ToString() << _T("  Expected: ") << expected.ToString();
		}
		catch (ParserError &e)
		{
			*m_stream << _T("\n  ") << p.GetExpr() << _T(" : ") << e.GetMsg();
		}
		iNumErr++;
	};

	std::unique_ptr<ParserX> p1(new ParserX());
	Check(*p1, _T("det([2 0;0 4])"), (float_type)8);
	p1->SetLinAlg(std::make_shared<TestAlg>());
	Check(*p1, nullptr, (float_type)42);
	Check(*p1, _T("det([1i 1;1 1])"), (float_type)43);
	Check(*p1, _T("([1 2;3 4]\\[5;6])[1]"), (float_type)3);
	Check(*p1, _T("inv([1 2;3 4])[0]"), (float_type)3);
	Check(*p1, _T("([1 2;3 4]^-1)[0]"), (float_type)3);

	// Copies use the implementation of the original, but are independent of it
	ParserX p2(*p1);
	p1->SetLinAlg(nullptr);
	Check(*p1, _T("det([2 0;0 4])"), (float_type)8);
	p1.reset();
	Check(p2, _T("det([2 0;0 4])"), (float_type)42);

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestMatrixStorage()
{
	int iNumErr = 0;
	*m_stream << _T("testing matrix storage and assignments to matrix elements...");
	m_bMatlabIndex = true;

	// (a=1, b=2, c=3, m2 = [1 2 3;4 5 6;7 8 9], m3 = [1 2;3 4], va = [1;2;3], vb = [4;3;2])
	const char_type *szPairs[][2] = {
		// boolean values become numbers
		{ _T("[true 1]"), _T("[1 1]") },
		{ _T("[2 true]+1"), _T("[3 2]") },
		{ _T("[true false]"), _T("[1 0]==1") },
		{ _T("[[true false] 5]"), _T("[1 0 5]") },
		{ _T("[true;\"a\"]"), _T("[true;\"a\"]") },
		{ _T("[[true;2] [\"a\";3]](2)"), _T("2") },
		// single elements
		{ _T("m3(1,2)=7\nm3"), _T("[1 7;3 4]") },
		{ _T("m3(3)=7\nm3"), _T("[1 7;3 4]") },
		{ _T("m3(end,end)=7\nm3"), _T("[1 2;3 7]") },
		{ _T("a(1)=7\na"), _T("7") },
		{ _T("m3(2,1)=\"x\"\nm3"), _T("[1 2;\"x\" 4]") },
		{ _T("m3(1)=true\nm3"), _T("m3") },
		{ _T("a=[true false]\na(1)=5\na"), _T("[5 0]") },
		{ _T("a=va>1\na(1)=5\na"), _T("[5;1;1]") },
		{ _T("a=1:3\na(2)=true\na"), _T("[1 1 3]") },
		{ _T("a=[1 2;3 4]\na(1,1)=9\nb=a\nb(1,1)=5\na"), _T("[9 2;3 4]") },
		// several elements
		{ _T("m3(1,:)=[7 8]\nm3"), _T("[7 8;3 4]") },
		{ _T("m3(1,:)=[7;8]\nm3"), _T("[7 8;3 4]") },
		{ _T("m3(:,2)=0\nm3"), _T("[1 0;3 0]") },
		{ _T("m3(:)=5:8\nm3"), _T("[5 7;6 8]") },
		{ _T("m2(2:3,2:3)=m3\nm2"), _T("[1 2 3;4 1 2;7 3 4]") },
		{ _T("va([3 1])=[8 9]\nva"), _T("[9;2;8]") },
		{ _T("va([3 1 2])=va\nva"), _T("[2;3;1]") },
		{ _T("m3(1,:)=m3(2,:)\nm3"), _T("[3 4;3 4]") },
		{ _T("m3(1,:)=[7 8]"), _T("[7 8]") },
		// conditions
		{ _T("va(va>1)=0\nva"), _T("[1;0;0]") },
		{ _T("va(va>1)=[8 9]\nva"), _T("[1;8;9]") },
		{ _T("va(va>5)=0\nva"), _T("[1;2;3]") },
		{ _T("m3(m3>2)=0\nm3"), _T("[1 2;0 0]") },
		{ _T("a(a>5)=0\na"), _T("1") },
		{ _T("a(a<5)=0\na"), _T("0") },
	};

	for (const auto &sz : szPairs)
	{
		// The second evaluation must not see the changes of the first one
		const string_type sExpr(sz[0]);
		if (sExpr.find(_T('\n')) == string_type::npos)
		{
			iNumErr += PairTest(sExpr, sz[1]);
			continue;
		}

		for (unsigned package : { pckALL_COMPLEX, pckALL_NON_COMPLEX })
		{
			for (bool bPacked : { true, false })
			{
				Value a((float_type)1), b((float_type)2), va(matrix_type(3, 1, std::vector<float_type>{ 1, 2, 3 })),
					m2(matrix_type(3, 3, std::vector<float_type>{ 1, 4, 7, 2, 5, 8, 3, 6, 9 })), m3(matrix_type(2, 2, std::vector<float_type>{ 1, 3, 2, 4 }));

				// At turns the matrices into arrays of values
				if (!bPacked)
				{
					va.At(0);
					m2.At(0, 0);
					m3.At(0, 0);
				}

				ParserX p(package);
				if (m_bMatlabIndex)
					p.SetIndexStyle(idxPARENTHESES, 1);
				p.DefineVar(_T("a"), Variable(&a));
				p.DefineVar(_T("b"), Variable(&b));
				p.DefineVar(_T("va"), Variable(&va));
				p.DefineVar(_T("m2"), Variable(&m2));
				p.DefineVar(_T("m3"), Variable(&m3));

				ParserTester::c_iCount++;
				try
				{
					p.SetExpr(sz[1]);
					Value expected = p.Eval();
					p.SetExpr(sExpr);
					Value result = p.Eval();
					if (result != expected)
					{
						*m_stream << _T("\n  ") << sExpr << _T(" : ") << result.ToString() << _T("  Expected: ") << expected.ToString();
						iNumErr++;
					}
				}
				catch (ParserError &e)
				{
					*m_stream << _T("\n  ") << sExpr << _T(" : ") << e.GetMsg();
					iNumErr++;
				}
			}
		}
	}

	iNumErr += EqnTest(_T("va(1)+=5\nva(1)"), (float_type)6.0, true, -1, true);
	iNumErr += EqnTest(_T("m2(2,2)*=5\nm2(2,2)"), (float_type)25.0, true, -1, true);
	iNumErr += EqnTest(_T("va(va>2)-=5\nva(3)"), (float_type)-2.0, true, -1, true);
	iNumErr += EqnTest(_T("va(1)=2i\nva(1)+va(2)"), cmplx_type(2, 2), true, -1, true);
	iNumErr += ThrowTest(_T("m2(1,:)=[1 2]"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("m2(1:2,1:2)=1:4"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("va(va>5)=[1 2]"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("va(4)=1"), ecINDEX_OUT_OF_BOUNDS);
	iNumErr += ThrowTest(_T("va(3)=(va=1)"), ecMATRIX_DIMENSION_MISMATCH);
	iNumErr += ThrowTest(_T("(va+1)(1)=2"), ecASSIGNEMENT_TO_VALUE);
	iNumErr += ThrowTest(_T("va(1)+1=2"), ecASSIGNEMENT_TO_VALUE);
	iNumErr += ThrowTest(_T("va(1:2)+=1"), ecEVAL);

	// The kind of storage
	struct { const char_type *szExpr; char_type type; } storage[] = {
		{ _T("[1 2;3 4]"), 'f' }, { _T("1:3"), 'f' }, { _T("[1 2]>1"), 'b' }, { _T("[true false]"), 'b' }, { _T("[1 2i]"), 'c' }, 
		{ _T("[1 2i]*2"), 'c' }, { _T("[1 2i].*[1 1i]"), 'f' }, { _T("[1i 1i]'*[1i 1i]"), 'f' }, { _T("sin([1 2])"), 'f' },
		{ _T("sqrt([4 -4])"), 'c' }, { _T("[true 1]"), 'f' }, { _T("[\"a\" 1]"), 'm' }, { _T("[1 2;3 4]*[1 2;3 4]"), 'f' },
		{ _T("[1 2i](1)+[1 1]"), 'f' }, { _T("[1 2i 3]([1 3])"), 'f' }, { _T("inv([1 2;3 4])"), 'f' }, { _T("[1 2i]'"), 'c' },
	};

	for (const auto &item : storage)
	{
		ParserTester::c_iCount++;
		ParserX p;
		if (m_bMatlabIndex)
			p.SetIndexStyle(idxPARENTHESES, 1);
		try
		{
			p.SetExpr(item.szExpr);
			const char_type type = p.Eval().GetArray().GetType();
			if (type == item.type)
				continue;

			*m_stream << _T("\n  ") << item.szExpr << _T(" : storage ") << type << _T("  Expected: ") << item.type;
		}
		catch (ParserError &e)
		{
			*m_stream << _T("\n  ") << item.szExpr << _T(" : ") << e.GetMsg();
		}
		iNumErr++;
	}

	// Access by the host application
	auto Check = [&](bool bOk, const char_type *szWhat)
	{
		ParserTester::c_iCount++;
		if (!bOk)
		{
			*m_stream << _T("\n  ") << szWhat;
			iNumErr++;
		}
	};

	Value m(matrix_type(2, 2, std::vector<float_type>{ 1, 3, 2, 4 }));
	const float_type *pData = m.GetArray().GetData<float_type>();
	Check(pData && pData[1] == 3 && pData[2] == 2, _T("elements must be stored column by column"));
	Check(m.GetArray().GetData<cmplx_type>() == nullptr, _T("no complex data expected"));

	// Expressions do not invalidate references to elements
	Value x;
	ParserX p;
	if (m_bMatlabIndex)
		p.SetIndexStyle(idxPARENTHESES, 1);
	p.DefineVar(_T("x"), Variable(&m.At(0, 0)));
	p.DefineVar(_T("y"), Variable(&m));
	p.SetExpr(_T("y=[5 6;7 8]\nx+1"));
	Check(p.Eval().GetFloat() == 6, _T("reference to an element is invalid"));
	p.SetExpr(_T("x=9\ny(1,1)"));
	Check(p.Eval().GetFloat() == 9, _T("change of an element is not visible"));
	p.SetExpr(_T("y(:)=true\nx"));
	Check(p.Eval().GetType() == 'b', _T("reference is invalid after changing elements"));

	matrix_type mat(2, 2);
	mat.Set(0, 1, Value(cmplx_type(0, 1)));
	Check(mat.GetType() == 'c' && mat.At(0, 1).GetImag() == 1 && mat.At(1, 1).GetFloat() == 0, _T("conversion to complex numbers failed"));
	mat.Set(1, 1, Value(_T("a")));
	Check(mat.GetType() == 'm' && mat.At(0, 1).GetImag() == 1 && mat.At(1, 1).GetString() == _T("a"), _T("conversion to values failed"));

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestIndexStyle()
{
	int iNumErr = 0;
	*m_stream << _T("testing index styles...");

	// Expected results are written without using an index, nullptr stands for an error.
	// (v = [10 20 30], mat = [1 2 3;4 5 6])
	struct { EIndexStyle style; int base; const char_type *szExpr; const char_type *szExpected; } tests[] = {
		// default, like version 4
		{ idxBRACKETS, 0, _T("v[0]"), _T("10") },
		{ idxBRACKETS, 0, _T("mat[0,1]"), _T("2") },
		{ idxBRACKETS, 0, _T("mat[1,0]"), _T("4") },
		{ idxBRACKETS, 0, _T("mat[1]"), _T("4") },
		{ idxBRACKETS, 0, _T("v[end]"), _T("30") },
		{ idxBRACKETS, 0, _T("mat[end,end]"), _T("6") },
		{ idxBRACKETS, 0, _T("mat[end]"), _T("6") },
		{ idxBRACKETS, 0, _T("mat[1,:]"), _T("[4 5 6]") },
		{ idxBRACKETS, 0, _T("mat[:,end]"), _T("[3;6]") },
		{ idxBRACKETS, 0, _T("v[:]"), _T("[10;20;30]") },
		{ idxBRACKETS, 0, _T("v[0:1]"), _T("[10 20]") },
		{ idxBRACKETS, 0, _T("v[end:-1:0]"), _T("[30 20 10]") },
		{ idxBRACKETS, 0, _T("v[[2 0]]"), _T("[30 10]") },
		{ idxBRACKETS, 0, _T("v[v>10]"), _T("[20 30]") },
		{ idxBRACKETS, 0, _T("v[v[0]/10]"), _T("20") },
		{ idxBRACKETS, 0, _T("v[(1)]*(2)"), _T("40") },
		{ idxBRACKETS, 0, _T("[7 8 9][1]"), _T("8") },
		{ idxBRACKETS, 0, _T("(v+1)[1]"), _T("21") },
		{ idxBRACKETS, 0, _T("v'[2]"), _T("30") },
		{ idxBRACKETS, 0, _T("v[1:2][1]"), _T("30") },
		{ idxBRACKETS, 0, _T("[v[1]]"), _T("20") },
		{ idxBRACKETS, 0, _T("[v [1]]"), _T("[10 20 30 1]") },
		{ idxBRACKETS, 0, _T("[v[0] v[1];1 2]"), _T("[10 20;1 2]") },
		{ idxBRACKETS, 0, _T("[v[0], -v[1]]"), _T("[10 -20]") },
		{ idxBRACKETS, 0, _T("sum(v[0:1])"), _T("30") },
		{ idxBRACKETS, 0, _T("true ? v[0] : v[1]"), _T("10") },
		{ idxBRACKETS, 0, _T("mat[0,1]=9\nmat"), _T("[1 9 3;4 5 6]") },
		{ idxBRACKETS, 0, _T("v[v>10]=0\nv"), _T("[10 0 0]") },
		{ idxBRACKETS, 0, _T("v[0]+=1\nv"), _T("[11 20 30]") },
		{ idxBRACKETS, 0, _T("[a,b]=max(v)\nb"), _T("2") },
		{ idxBRACKETS, 0, _T("[a,b]=max(v)\nv[b]"), _T("30") },
		{ idxBRACKETS, 0, _T("[a,b]=min(v)\nb"), _T("0") },
		{ idxBRACKETS, 0, _T("[a,b]=max(4,9,2)\nb"), _T("1") },
		{ idxBRACKETS, 0, _T("[a,b]=sort([3 1 2])\nb"), _T("[1 2 0]") },
		{ idxBRACKETS, 0, _T("size(mat)"), _T("[2 3]") },
		{ idxBRACKETS, 0, _T("v[3]"), nullptr },
		{ idxBRACKETS, 0, _T("v[-1]"), nullptr },
		{ idxBRACKETS, 0, _T("mat[2,0]"), nullptr },
		{ idxBRACKETS, 0, _T("v(0)"), nullptr },
		{ idxBRACKETS, 0, _T("v[0)"), nullptr },
		{ idxBRACKETS, 0, _T("(v[0)]"), nullptr },
		{ idxBRACKETS, 0, _T("[v[0]"), nullptr },
		{ idxBRACKETS, 0, _T("v[0"), nullptr },
		{ idxBRACKETS, 0, _T("v[]"), nullptr },
		{ idxBRACKETS, 0, _T("v[0;1]"), nullptr },
		{ idxBRACKETS, 0, _T("sin[0]"), nullptr },
		{ idxBRACKETS, 0, _T("end"), nullptr },
		// like MATLAB
		{ idxPARENTHESES, 1, _T("mat(1,2)"), _T("2") },
		{ idxPARENTHESES, 1, _T("v(end)"), _T("30") },
		{ idxPARENTHESES, 1, _T("[a,b]=max(v)\nb"), _T("3") },
		{ idxPARENTHESES, 1, _T("mat[1,2]"), nullptr },
		{ idxPARENTHESES, 1, _T("v(0)"), nullptr },
		{ idxPARENTHESES, 1, _T("v(:]"), nullptr },
		// other combinations
		{ idxPARENTHESES, 0, _T("mat(0,1)"), _T("2") },
		{ idxPARENTHESES, 0, _T("v(0:end)"), _T("[10 20 30]") },
		{ idxPARENTHESES, 0, _T("v(3)"), nullptr },
		{ idxPARENTHESES, 0, _T("v[0]"), nullptr },
		{ idxBRACKETS, 1, _T("mat[1,2]"), _T("2") },
		{ idxBRACKETS, 1, _T("v[end]"), _T("30") },
		{ idxBRACKETS, 1, _T("v[0]"), nullptr },
		{ idxBRACKETS, 1, _T("v(1)"), nullptr },
	};

	for (const auto &test : tests)
	{
		for (unsigned package : { pckALL_COMPLEX, pckALL_NON_COMPLEX })
		{
			Value a((float_type)0), b((float_type)0), v(matrix_type(1, 3, std::vector<float_type>{ 10, 20, 30 })),
				mat(matrix_type(2, 3, std::vector<float_type>{ 1, 4, 2, 5, 3, 6 }));

			ParserX parser(package);
			parser.DefineVar(_T("a"), Variable(&a));
			parser.DefineVar(_T("b"), Variable(&b));
			parser.DefineVar(_T("v"), Variable(&v));
			parser.DefineVar(_T("mat"), Variable(&mat));
			parser.SetIndexStyle(test.style, test.base);

			// Copies use the same style
			ParserX p(parser);
			ParserTester::c_iCount++;
			string_type sResult;
			bool bOk;
			try
			{
				p.SetExpr(test.szExpr);
				Value result = p.Eval();
				sResult = result.ToString();
				bOk = test.szExpected != nullptr;
				if (bOk)
				{
					p.SetExpr(test.szExpected);
					bOk = result == p.Eval();
				}
			}
			catch (ParserError &e)
			{
				sResult = e.GetMsg();
				bOk = test.szExpected == nullptr && e.GetCode() != ecINTERNAL_ERROR && e.GetCode() != ecGENERIC;
			}

			if (!bOk)
			{
				*m_stream << _T("\n  ") << test.szExpr << _T(" (first index ") << test.base << _T("): ") << sResult;
				iNumErr++;
			}
		}
	}

	// Changing the style of an expression that was already evaluated
	Value v(matrix_type(1, 3, std::vector<float_type>{ 10, 20, 30 }));
	ParserX p;
	p.DefineVar(_T("v"), Variable(&v));
	p.SetExpr(_T("v[1]"));
	ParserTester::c_iCount += 2;
	bool bOk = p.GetIndexStyle() == idxBRACKETS && p.GetIndexBase() == 0 && p.Eval().GetFloat() == 20;
	p.SetIndexStyle(idxBRACKETS, 1);
	bOk &= p.Eval().GetFloat() == 10;
	if (!bOk)
	{
		*m_stream << _T("\n  wrong default or changing the first index has no effect");
		iNumErr++;
	}

	try
	{
		p.SetIndexStyle(idxPARENTHESES, 2);
		*m_stream << _T("\n  invalid first index accepted");
		iNumErr++;
	}
	catch (ParserError&)
	{
		if (p.GetIndexBase() != 1)
			iNumErr++;
	}

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestRange()
{
	int iNumErr = 0;
	*m_stream << _T("testing ranges...");
	m_bMatlabIndex = true;

	// Expressions yielding the same result. (m2 = [1 2 3;4 5 6;7 8 9], va = [1;2;3])
	const char_type *szPairs[][2] = {
		// range operator
		{ _T("1:3"), _T("[1 2 3]") },
		{ _T("1 : 3"), _T("[1 2 3]") },
		{ _T("a:c"), _T("[1 2 3]") },
		{ _T("1:2:7"), _T("[1 3 5 7]") },
		{ _T("1:2:8"), _T("[1 3 5 7]") },
		{ _T("3:-1:1"), _T("[3 2 1]") },
		{ _T("-1:1"), _T("[-1 0 1]") },
		{ _T("1:1+2"), _T("[1 2 3]") },
		{ _T("(1:3)'"), _T("[1;2;3]") },
		{ _T("0:0.5:1"), _T("[0 0.5 1]") },
		{ _T("size(0:0.1:0.3)"), _T("[1 4]") },
		{ _T("size(0:0.1:1)"), _T("[1 11]") },
		{ _T("size(1:-0.1:0)"), _T("[1 11]") },
		{ _T("1:1"), _T("1") },
		{ _T("[1:3 5]"), _T("[1 2 3 5]") },
		{ _T("[1:2;3:4]"), _T("[1 2;3 4]") },
		{ _T("sum(1,(1:3)(2))"), _T("3") },
		// conditional operator
		{ _T("a>b ? (1:3) : 5"), _T("5") },
		{ _T("a<b ? (1:3) : 5"), _T("[1 2 3]") },
		{ _T("a<b ? va(2:3) : 5"), _T("[2;3]") },
		{ _T("[a<b ? 1 : 2, 3:4]"), _T("[1 3 4]") },
		// selecting elements
		{ _T("va(2:3)"), _T("[2;3]") },
		{ _T("va'(2:3)"), _T("[2 3]") },
		{ _T("va([3 1])"), _T("[3;1]") },
		{ _T("va([3;1])"), _T("[3;1]") },
		{ _T("va'([3;1])"), _T("[3 1]") },
		{ _T("va([1 2;3 1])"), _T("[1 2;3 1]") },
		{ _T("va(:)"), _T("[1;2;3]") },
		{ _T("va'(:)"), _T("[1;2;3]") },
		{ _T("a([1 1 1])"), _T("[1 1 1]") },
		{ _T("m2(2)"), _T("4") },
		{ _T("m2([1 2])"), _T("[1 4]") },
		{ _T("m2([1;2])"), _T("[1;4]") },
		{ _T("m2(:)"), _T("[1;4;7;2;5;8;3;6;9]") },
		{ _T("m2(1,:)"), _T("[1 2 3]") },
		{ _T("m2(:,1)"), _T("[1;4;7]") },
		{ _T("m2( : , 1 )"), _T("[1;4;7]") },
		{ _T("m2(:,:)"), _T("m2") },
		{ _T("m2(1:2,2:3)"), _T("[2 3;5 6]") },
		{ _T("m2([3 1],[1 3])"), _T("[7 9;1 3]") },
		{ _T("m2(2,2:3)(1)"), _T("5") },
		// end
		{ _T("va(end)"), _T("3") },
		{ _T("va(end-1)"), _T("2") },
		{ _T("va(2:end)"), _T("[2;3]") },
		{ _T("va(end:-1:1)"), _T("[3;2;1]") },
		{ _T("va([1 end])"), _T("[1;3]") },
		{ _T("va(min(end,2))"), _T("2") },
		{ _T("va((end))"), _T("3") },
		{ _T("m2(end)"), _T("9") },
		{ _T("m2(end,1)"), _T("7") },
		{ _T("[1 2 3;4 5 6](end,end)"), _T("6") },
		{ _T("[1 2 3;4 5 6](1,end)"), _T("3") },
		{ _T("m2(2:end,end)"), _T("[6;9]") },
		{ _T("m2(va(end),va(end-1))"), _T("8") },
		{ _T("va(a>b ? 1 : end)"), _T("3") },
		{ _T("va(a<b ? end : 1)"), _T("3") },
		{ _T("a+va(a>b ? 1 : va(end))*2+va(end)"), _T("10") },
	};

	for (const auto &sz : szPairs)
		iNumErr += PairTest(sz[0], sz[1]);

	iNumErr += EqnTest(_T("a=1:3\na(2)=7\na(2)+a(end)"), (float_type)10.0, true);
	iNumErr += ThrowTest(_T("3:1"), ecEMPTY_MATRIX);
	iNumErr += ThrowTest(_T("1:0:3"), ecEMPTY_MATRIX);
	iNumErr += ThrowTest(_T("1:1e12"), ecEVAL);
	iNumErr += ThrowTest(_T("va:3"), ecEVAL);
	iNumErr += ThrowTest(_T("1:2:3:4"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("1:"), ecUNEXPECTED_EOF);
	iNumErr += ThrowTest(_T("1::3"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("a>b ? 1:3 : 5"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("sin(:)"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("[:]"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("va(:+1)"), ecUNEXPECTED_VAL);
	iNumErr += ThrowTest(_T("va(4)"), ecINDEX_OUT_OF_BOUNDS, -1, _T("va"));
	iNumErr += ThrowTest(_T("va(2:4)"), ecINDEX_OUT_OF_BOUNDS, -1, _T("va"));
	iNumErr += ThrowTest(_T("va(0:2)"), ecINDEX_OUT_OF_BOUNDS);
	iNumErr += ThrowTest(_T("va(end+1)"), ecINDEX_OUT_OF_BOUNDS);
	iNumErr += ThrowTest(_T("va(1:0.5:2)"), ecTYPE_CONFLICT_IDX);
	iNumErr += ThrowTest(_T("m2(1,2,end)"), ecINDEX_DIMENSION);

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestBinOp()
{
	int  iNumErr = 0;
	*m_stream << _T("testing binary operators...");
	float_type a = 1;

	// standard aperators
	iNumErr += EqnTest(_T("1+7"), (float_type)8.0, true);
	iNumErr += EqnTest(_T("10-1"), (float_type)9.0, true);
	iNumErr += EqnTest(_T("3*4"), (float_type)12.0, true);
	iNumErr += EqnTest(_T("10/2"), (float_type)5.0, true);
	// operator associativity
	iNumErr += EqnTest(_T("2^2^3"), (float_type)256.0, true);
	iNumErr += EqnTest(_T("3+4*2/(1-5)^2^3"), (float_type)3.0001220703125, true);
	iNumErr += EqnTest(_T("1/2/3"), (float_type)1.0 / (float_type)6.0, true);

	// operator precedencs
	iNumErr += EqnTest(_T("1+2-3*4/5^6"), (float_type)2.99923, true);
	iNumErr += EqnTest(_T("a+b-c*4/5^6"), (float_type)2.99923, true);
	iNumErr += EqnTest(_T("1^2/3*4-5+6"), (float_type)2.3333, true);
	iNumErr += EqnTest(_T("a^b/c*4-5+6"), (float_type)2.3333, true);
	iNumErr += EqnTest(_T("1+2*3"), (float_type)7.0, true);
	iNumErr += EqnTest(_T("a+b*c"), (float_type)7.0, true);
	iNumErr += EqnTest(_T("(1+2)*3"), (float_type)9.0, true);
	iNumErr += EqnTest(_T("(a+b)*c"), (float_type)9.0, true);
	iNumErr += EqnTest(_T("(1+2)*(-3)"), (float_type)-9.0, true);
	iNumErr += EqnTest(_T("(a+b)*(-c)"), (float_type)-9.0, true);
	iNumErr += EqnTest(_T("2/4"), (float_type)0.5, true);
	iNumErr += EqnTest(_T("4&4"), 4.0, true);
	iNumErr += EqnTest(_T("2+2&(a+b+c)"), 4.0, true);
	iNumErr += EqnTest(_T("3&3"), 3.0, true);
	iNumErr += EqnTest(_T("c&3"), 3.0, true);
	iNumErr += EqnTest(_T("(c)&3"), 3.0, true);
	iNumErr += EqnTest(_T("(a+b)&3"), 3.0, true);
	iNumErr += EqnTest(_T("(a+b+c)&6"), 6.0, true);
	iNumErr += EqnTest(_T("(1+2+3)&6"), 6.0, true);
	iNumErr += EqnTest(_T("3&c"), 3.0, true);
	iNumErr += EqnTest(_T("(a<<1)+2"), 4.0, true);
	iNumErr += EqnTest(_T("(a<<2)+2"), 6.0, true);
	iNumErr += EqnTest(_T("(a<<3)+2"), 10.0, true);
	iNumErr += EqnTest(_T("(a<<4)+2"), 18.0, true);
	iNumErr += EqnTest(_T("(a<<5)+2"), 34.0, true);
	iNumErr += EqnTest(_T("1<<31"), (float_type)2147483648, true);
	iNumErr += EqnTest(_T("-1<<31"), (float_type)-2147483648.0, true);
	iNumErr += EqnTest(_T("1<<45"), (float_type)35184372088832.0, true);
	iNumErr += EqnTest(_T("-1<<45"), (float_type)-35184372088832.0, true);
	iNumErr += EqnTest(_T("8<<-2"), 2.0, true);
	iNumErr += EqnTest(_T("8<<-4"), 0.0, true);
	// Issue 25: http://code.google.com/p/muparserx/issues/detail?id=25
	iNumErr += ThrowTest(_T("55<<2222222"), ecOVERFLOW);
	// Issue 16: http://code.google.com/p/muparserx/issues/detail?id=16
	iNumErr += EqnTest(_T("true  == true && false"), true == true && false, true);
	iNumErr += EqnTest(_T("false == true && false"), false == true && false, true);
	iNumErr += EqnTest(_T("a==1.0 && a==1.0"), a == 1.0 && a == 1.0, true);

	// bool operators for comparing values
	iNumErr += EqnTest(_T("a<b"), true, true);
	iNumErr += EqnTest(_T("b>a"), true, true);
	iNumErr += EqnTest(_T("a>a"), false, true);
	iNumErr += EqnTest(_T("a<a"), false, true);
	iNumErr += EqnTest(_T("a>a"), false, true);
	iNumErr += EqnTest(_T("a<=a"), true, true);
	iNumErr += EqnTest(_T("a<=b"), true, true);
	iNumErr += EqnTest(_T("b<=a"), false, true);
	iNumErr += EqnTest(_T("a>=a"), true, true);
	iNumErr += EqnTest(_T("b>=a"), true, true);
	iNumErr += EqnTest(_T("a>=b"), false, true);
	// The following equations were raising type conflict errors once
	// since the result of sqrt(1) is 1 which is an integer as fas as muParserX
	// is concerned:
	iNumErr += EqnTest(_T("sqrt(a)<sin(8)"), false, true);
	iNumErr += EqnTest(_T("sqrt(a)<=sin(8)"), false, true);
	iNumErr += EqnTest(_T("sqrt(a)>sin(8)"), true, true);
	iNumErr += EqnTest(_T("sqrt(a)>=sin(8)"), true, true);
	iNumErr += EqnTest(_T("sqrt(a)==sin(8)"), false, true);
	iNumErr += EqnTest(_T("sqrt(a)!=sin(8)"), true, true);
	iNumErr += EqnTest(_T("sqrt(a)+1.01"), (float_type)2.01, true);
	iNumErr += EqnTest(_T("sqrt(a)-1.01"), (float_type)-0.01, true);

	// interaction with sign operator
	iNumErr += EqnTest(_T("3-(-a)"), 4.0, true);
	iNumErr += EqnTest(_T("3--a"), 4.0, true);

	// Problems with small bogus real/imag values introduced due to limited floating point accuracy
	iNumErr += EqnTest(_T("(-2)^3"), -8.0, true);                 // may introduce incorrect imaginary value (When computed with the log/exp formula: -8 + 2.93e-15i)
	iNumErr += EqnTest(_T("imag((-2)^3)==0"), true, true);        // may introduce incorrect imaginary value (When computed with the log/exp formula: -8 + 2.93e-15i)

	// issue #112 (https://github.com/beltoforion/muparserx/issues/122)
	iNumErr += EqnTest(_T("123==\"abc\""), false, true);         // may introduce incorrect imaginary value (When computed with the log/exp formula: -8 + 2.93e-15i)

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestIfElse()
{
	int  iNumErr = 0;
	*m_stream << _T("testing if-else conditional...");

	float_type a = 1;

	// test case copied from muparser (https://oss-fuzz.com/testcase-detail/4777121158529024)
	iNumErr += ThrowTest(_T("3!=min(false?2>2,2>5,1:6)"), ecUNEXPECTED_COMMA);

	// test case copied from muparser (https://bugs.chromium.org/p/oss-fuzz/issues/detail?id=22922#c1)
	iNumErr += ThrowTest(_T("1?2:0?(7:1)"), ecMISSING_ELSE_CLAUSE);

	//  test case copied from muparser (https://bugs.chromium.org/p/oss-fuzz/issues/detail?id=23410)
	// with variations
	iNumErr += ThrowTest(_T(R"(false ? 4 : "", ? 4 : "", ? 4 : "")"), ecUNEXPECTED_COMMA);
	iNumErr += EqnTest(_T(R"(false ? "four" : 4)"), (int_type)4, true);
	iNumErr += EqnTest(_T(R"(true ? "four" : 4)"), _T("four"), true);
	iNumErr += EqnTest(_T(R"(true ? "foo" : "bar")"), _T("foo"), true);

	// test case and variations copied from muparser https://bugs.chromium.org/p/oss-fuzz/issues/detail?id=22938
	iNumErr += ThrowTest(_T("sum(false?1,0,0:3)"), ecUNEXPECTED_COMMA);
	iNumErr += ThrowTest(_T("sum(false?(1,0,0):3)"), ecUNEXPECTED_COMMA);
	iNumErr += ThrowTest(_T("sum(2>3?2,4,2:4)"), ecUNEXPECTED_COMMA);
	iNumErr += ThrowTest(_T("sum(2>3?2,4,sin(2):4)"), ecUNEXPECTED_COMMA);
	iNumErr += ThrowTest(_T("sum(2>3?sin(2),4,2:4)"), ecUNEXPECTED_COMMA);
	iNumErr += ThrowTest(_T("sum(2>3?sin(a),4,2:4)"), ecUNEXPECTED_COMMA);
	iNumErr += ThrowTest(_T("sum(2>3?sin(2),4,2:4)"), ecUNEXPECTED_COMMA);

	// Test error detection
	iNumErr += ThrowTest(_T(": 2"), ecMISPLACED_COLON);
	iNumErr += ThrowTest(_T("? 1 : 2"), ecUNEXPECTED_CONDITIONAL);
	iNumErr += ThrowTest(_T("(a<b) ? (b<c) ? 1 : 2"), ecMISSING_ELSE_CLAUSE);
	iNumErr += ThrowTest(_T("(a<b) ? 1"), ecMISSING_ELSE_CLAUSE);
	iNumErr += ThrowTest(_T("(a<b) ? a"), ecMISSING_ELSE_CLAUSE);
	iNumErr += ThrowTest(_T("(a<b) ? a+b"), ecMISSING_ELSE_CLAUSE);
	iNumErr += ThrowTest(_T("(true) ? 1 : 2 : 3"), ecMISPLACED_COLON);

	iNumErr += ThrowTest(_T("1==?"), ecUNEXPECTED_CONDITIONAL);
	iNumErr += ThrowTest(_T("1+?"), ecUNEXPECTED_CONDITIONAL);  // bin oprt + ?
	iNumErr += ThrowTest(_T("1!?"), ecUNEXPECTED_CONDITIONAL);  // postfix + ?
	iNumErr += ThrowTest(_T("-?"), ecUNEXPECTED_CONDITIONAL);  // infix + ?

	iNumErr += EqnTest(_T("(true) ? 128 : 255"), 128.0, true);
	iNumErr += EqnTest(_T("(1<2) ? 128 : 255"), 128.0, true);
	iNumErr += EqnTest(_T("(a<b) ? 128 : 255"), 128.0, true);
	iNumErr += EqnTest(_T("((a>b) ? true : false) ? 1 : 2"), 2.0, true);
	iNumErr += EqnTest(_T("((a>b) ? true : false) ? 1 : sum((a>b) ? 1 : 2)"), 2.0, true);
	iNumErr += EqnTest(_T("((a>b) ? false : true) ? 1 : sum((a>b) ? 1 : 2)"), 1.0, true);
	iNumErr += EqnTest(_T("(true) ? 10 : 11"), 10.0, true);
	iNumErr += EqnTest(_T("(true) ? a+b : c+d"), 3.0, true);
	iNumErr += EqnTest(_T("(true) ? false : true"), false, true);
	iNumErr += EqnTest(_T("(false) ? 10 : 11"), 11.0, true);
	iNumErr += EqnTest(_T("(false) ? a+b : c+d"), 1.0, true);
	iNumErr += EqnTest(_T("(false) ? false : true"), true, true);
	iNumErr += EqnTest(_T("(a<b) ? 10 : 11"), 10.0, true);
	iNumErr += EqnTest(_T("(a>b) ? 10 : 11"), 11.0, true);
	iNumErr += EqnTest(_T("(a<b) ? c : d"), 3.0, true);
	iNumErr += EqnTest(_T("(a>b) ? c : d"), -2.0, true);
	iNumErr += EqnTest(_T("(a>b) ? true : false"), false, true);

	// With multiarg functions
	iNumErr += EqnTest(_T("sum((a>b) ? 1 : 2)"), 2.0, true);
	iNumErr += EqnTest(_T("sum((a>b) ? 1 : 2, 100)"), 102.0, true);
	iNumErr += EqnTest(_T("sum((true) ? 1 : 2)"), 1.0, true);
	iNumErr += EqnTest(_T("sum((true) ? 1 : 2, 100)"), 101.0, true);
	iNumErr += EqnTest(_T("sum(3, (a>b) ? 3 : 10)"), 13.0, true);
	iNumErr += EqnTest(_T("sum(3, (a<b) ? 3 : 10)"), 6., true);
	iNumErr += EqnTest(_T("sum(3, (a>b) ? 3 : 10)*10"), 130.0, true);
	iNumErr += EqnTest(_T("sum(3, (a<b) ? 3 : 10)*10"), 60.0, true);
	iNumErr += EqnTest(_T("10*sum(3, (a>b) ? 3 : 10)"), 130.0, true);
	iNumErr += EqnTest(_T("10*sum(3, (a<b) ? 3 : 10)"), 60.0, true);
	iNumErr += EqnTest(_T("(a<b) ? sum(3, (a<b) ? 3 : 10)*10 : 99"), 60.0, true);
	iNumErr += EqnTest(_T("(a>b) ? sum(3, (a<b) ? 3 : 10)*10 : 99"), 99.0, true);
	iNumErr += EqnTest(_T("(a<b) ? sum(3, (a<b) ? 3 : 10,10,20)*10 : 99"), 360.0, true);
	iNumErr += EqnTest(_T("(a>b) ? sum(3, (a<b) ? 3 : 10,10,20)*10 : 99"), 99.0, true);
	iNumErr += EqnTest(_T("(a>b) ? sum(3, (a<b) ? 3 : 10,10,20)*10 : sum(3, (a<b) ? 3 : 10)*10"), 60.0, true);

	iNumErr += EqnTest(_T("(a<b)&&(a<b) ? 128 : 255"), 128.0, true);
	iNumErr += EqnTest(_T("(a>b)&&(a<b) ? 128 : 255"), 255.0, true);
	iNumErr += EqnTest(_T("(1<2)&&(1<2) ? 128 : 255"), 128.0, true);
	iNumErr += EqnTest(_T("(1>2)&&(1<2) ? 128 : 255"), 255.0, true);
	iNumErr += EqnTest(_T("((1<2)&&(1<2)) ? 128 : 255"), 128.0, true);
	iNumErr += EqnTest(_T("((1>2)&&(1<2)) ? 128 : 255"), 255.0, true);
	iNumErr += EqnTest(_T("((a<b)&&(a<b)) ? 128 : 255"), 128.0, true);
	iNumErr += EqnTest(_T("((a>b)&&(a<b)) ? 128 : 255"), 255.0, true);

	// nested conditionals with brackets
	iNumErr += EqnTest(_T("(a<b) ? ((b<c) ? 2*(a+b) : 2) : 3"), 6., true);
	iNumErr += EqnTest(_T("(a<b) ? 3 : ((b<c) ? 2*(a+b) : 2)"), 3., true);
	iNumErr += EqnTest(_T("(a<b) ? ((b>c) ? 1 : 2) : 3"), 2., true);
	iNumErr += EqnTest(_T("(a>b) ? ((b<c) ? 1 : 2) : 3"), 3., true);
	iNumErr += EqnTest(_T("(a>b) ? ((b>c) ? 1 : 2) : 3"), 3., true);

	// nested conditionals without brackets
	iNumErr += EqnTest(_T("(a<b) ? (b<c) ? 1 : 2 : 3"), 1., true);
	iNumErr += EqnTest(_T("(a<b) ? (b>c) ? 1 : 2 : 3"), 2., true);
	iNumErr += EqnTest(_T("(a>b) ? (b<c) ? 1 : 2 : 3"), 3., true);
	iNumErr += EqnTest(_T("(a>b) ? (b>c) ? 1 : 2 : 3"), 3., true);

	// Neue Tests
	iNumErr += EqnTest(_T("(a<b)&&(a<b) ? 128 : 255"), 128., true);
	iNumErr += EqnTest(_T("(a>b)&&(a<b) ? 128 : 255"), 255., true);
	iNumErr += EqnTest(_T("(1<2)&&(1<2) ? 128 : 255"), 128., true);
	iNumErr += EqnTest(_T("(1>2)&&(1<2) ? 128 : 255"), 255., true);
	iNumErr += EqnTest(_T("((1<2)&&(1<2)) ? 128 : 255"), 128., true);
	iNumErr += EqnTest(_T("((1>2)&&(1<2)) ? 128 : 255"), 255., true);
	iNumErr += EqnTest(_T("((a<b)&&(a<b)) ? 128 : 255"), 128., true);
	iNumErr += EqnTest(_T("((a>b)&&(a<b)) ? 128 : 255"), 255., true);

	iNumErr += EqnTest(_T("1>0 ? 1>2 ? 128 : 255 : 1>0 ? 32 : 64"), 255., true);
	iNumErr += EqnTest(_T("1>0 ? 1>2 ? 128 : 255 :(1>0 ? 32 : 64)"), 255., true);
	iNumErr += EqnTest(_T("1>0 ? 1>0 ? 128 : 255 : 1>2 ? 32 : 64"), 128., true);
	iNumErr += EqnTest(_T("1>0 ? 1>0 ? 128 : 255 :(1>2 ? 32 : 64)"), 128., true);
	iNumErr += EqnTest(_T("1>2 ? 1>2 ? 128 : 255 : 1>0 ? 32 : 64"), 32., true);
	iNumErr += EqnTest(_T("1>2 ? 1>0 ? 128 : 255 : 1>2 ? 32 : 64"), 64., true);
	iNumErr += EqnTest(_T("1>0 ? 50 :  1>0 ? 128 : 255"), 50., true);
	iNumErr += EqnTest(_T("1>0 ? 50 : (1>0 ? 128 : 255)"), 50., true);
	iNumErr += EqnTest(_T("1>0 ? 1>0 ? 128 : 255 : 50"), 128., true);
	iNumErr += EqnTest(_T("1>2 ? 1>2 ? 128 : 255 : 1>0 ? 32 : 1>2 ? 64 : 16"), 32., true);
	iNumErr += EqnTest(_T("1>2 ? 1>2 ? 128 : 255 : 1>0 ? 32 :(1>2 ? 64 : 16)"), 32., true);
	iNumErr += EqnTest(_T("1>0 ? 1>2 ? 128 : 255 :  1>0 ? 32 :1>2 ? 64 : 16"), 255., true);
	iNumErr += EqnTest(_T("1>0 ? 1>2 ? 128 : 255 : (1>0 ? 32 :1>2 ? 64 : 16)"), 255., true);
	iNumErr += EqnTest(_T("true ? false ? 128 : 255 : true ? 32 : 64"), 255., true);

	// assignment operators
	iNumErr += EqnTest(_T("a= false ? 128 : 255"), 255., true);
	iNumErr += EqnTest(_T("a=((a>b)&&(a<b)) ? 128 : 255"), 255., true);
	iNumErr += EqnTest(_T("c=(a<b)&&(a<b) ? 128 : 255"), 128., true);

	iNumErr += EqnTest(_T("a=true?b=true?3:4:5"), 3., true);
	iNumErr += EqnTest(_T("a=false?b=true?3:4:5"), 5., true);

	iNumErr += EqnTest(_T("a=true?5:b=true?3:4"), 5., true);
	iNumErr += EqnTest(_T("a=false?5:b=true?3:4"), 3., true);

	// Issue 42:  	?: operator must be last in expression
	// https://code.google.com/p/muparserx/issues/detail?id=42
	iNumErr += EqnTest(_T("abs(0.1) < 0.25 ? (-1) : (1) + 1"), fabs(0.1) < 0.25 ? (-1.) : (1.) + 1, true);
	iNumErr += EqnTest(_T("abs(a) < 0.25 ? (-1) : (1) + 1"), fabs(a) < 0.25 ? (-1.) : (1.) + 1, true);
	iNumErr += EqnTest(_T("(abs(a) < 0.25 ? -1 : 1)"), (abs(a) < 0.25 ? -1. : 1.), true);

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestEqn()
{
	int  iNumErr = 0;
	*m_stream << _T("testing sample equations...");

	// test case copied from muparser: https://oss-fuzz.com/testcase-detail/5106868061208576
	iNumErr += ThrowTest(_T(R"("","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",8)"), ecUNEXPECTED_COMMA);
	iNumErr += ThrowTest(_T(R"("","",9)"), ecUNEXPECTED_COMMA);

	// test case copied from muparser: https://bugs.chromium.org/p/oss-fuzz/issues/detail?id=23330#c1
	iNumErr += ThrowTest(_T("6, +, +, +, +, +, +, +, +, +, +, +, +, +, +, 1, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +, +"), ecUNEXPECTED_COMMA);

//	iNumErr += ThrowTest(_T("1e1234"), ecUNASSIGNABLE_TOKEN);
//	iNumErr += ThrowTest(_T("-1e1234"), ecUNASSIGNABLE_TOKEN);
;
	iNumErr += EqnTest(_T("1e1234"), std::numeric_limits<float_type>::infinity(), true);
	iNumErr += EqnTest(_T("-1e1234"), -std::numeric_limits<float_type>::infinity(), true);

	iNumErr += EqnTest(_T("-2--8"), (float_type)6.0, true);
	iNumErr += EqnTest(_T("2*(a=9)*3"), 54., true);

	// Functions
	iNumErr += EqnTest(_T("10*strlen(toupper(\"12345\"))"), 50., true);

	// hex value recognition
	iNumErr += EqnTest(_T("0xff"), 255., true);
	iNumErr += EqnTest(_T("10+0xff"), 265., true);
	iNumErr += EqnTest(_T("0xff+10"), 265., true);
	iNumErr += EqnTest(_T("10*0xff"), 2550., true);
	iNumErr += EqnTest(_T("0xff*10"), 2550., true);
	iNumErr += EqnTest(_T("10+0xff+1"), 266., true);
	iNumErr += EqnTest(_T("1+0xff+10"), 266., true);

	// ...
	iNumErr += EqnTest(_T("exp(ln(7))"), 7., true);
	iNumErr += EqnTest(_T("e^ln(7)"), 7., true);
	iNumErr += EqnTest(_T("e^(ln(7))"), 7., true);
	iNumErr += EqnTest(_T("(e^(ln(7)))"), 7., true);
	iNumErr += EqnTest(_T("1-(e^(ln(7)))"), -6., true);
	iNumErr += EqnTest(_T("2*(e^(ln(7)))"), 14., true);
	iNumErr += EqnTest(_T("10^log10(5)"), 5., true);
	iNumErr += EqnTest(_T("10^log10(5)"), 5., true);
	iNumErr += EqnTest(_T("2^log2(4)"), (float_type)4.0, true);
	iNumErr += EqnTest(_T("-(sin(0)+1)"), (float_type)-1.0, true);
	iNumErr += EqnTest(_T("-(2^1.1)"), (float_type)-2.14354692, true);

	// infix + postfix operator in arguments for binary operators (Reference: Matlab)
	iNumErr += EqnTest(_T("-sin(8)*1m*6"), (float_type)-0.00593615, true);
	iNumErr += EqnTest(_T("-sin(8)*1m/6"), (float_type)-1.6489e-4, true);
	iNumErr += EqnTest(_T("-sin(8)*1m+6"), (float_type)5.99901, true);
	iNumErr += EqnTest(_T("-sin(8)*1m-6"), (float_type)-6.000989, true);

	iNumErr += EqnTest(_T("(cos(2.41)/b)"), (float_type)-0.372056, true);

	// long formula (Reference: Matlab)
	iNumErr += EqnTest(
		_T("(((-9))-e/(((((((pi-(((-7)+(-3)/4/e))))/(((-5))-2)-((pi+(-0))*(sqrt((e+e))*(-8))*(((-pi)+(-pi)-(-9)*(6*5))")
		_T("/(-e)-e))/2)/((((sqrt(2/(-e)+6)-(4-2))+((5/(-2))/(1*(-pi)+3))/8)*pi*((pi/((-2)/(-6)*1*(-1))*(-6)+(-e)))))/")
		_T("((e+(-2)+(-e)*((((-3)*9+(-e)))+(-9)))))))-((((e-7+(((5/pi-(3/1+pi)))))/e)/(-5))/(sqrt((((((1+(-7))))+((((-")
		_T("e)*(-e)))-8))*(-5)/((-e)))*(-6)-((((((-2)-(-9)-(-e)-1)/3))))/(sqrt((8+(e-((-6))+(9*(-9))))*(((3+2-8))*(7+6")
		_T("+(-5))+((0/(-e)*(-pi))+7)))+(((((-e)/e/e)+((-6)*5)*e+(3+(-5)/pi))))+pi))/sqrt((((9))+((((pi))-8+2))+pi))/e")
		_T("*4)*((-5)/(((-pi))*(sqrt(e)))))-(((((((-e)*(e)-pi))/4+(pi)*(-9)))))))+(-pi)"), (float_type)-12.23016549, true);

	// long formula (Reference: Matlab)
	iNumErr += EqnTest(_T("1+2-3*4/5^6*(2*(1-5+(3*7^9)*(4+6*7-3)))+12"), (float_type)-7995810.09926, true);

	/* <ibg 20100321 atan currently unsupported/>

	// long formula (Reference: Matlab)
	iNumErr += EqnTest(
	"(atan(sin((((((((((((((((pi/cos((a/((((0.53-b)-pi)*e)/b))))+2.51)+a)-0.54)/0.98)+b)*b)+e)/a)+b)+a)+b)+pi)/e"
	")+a)))*2.77)", -2.16995656, true);
	*/

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestScript()
{
	int  iNumErr = 0;
	*m_stream << _T("testing script features...");

	// Test error detection
	iNumErr += ThrowTest(_T("sin(\n"), ecUNEXPECTED_NEWLINE);
	iNumErr += ThrowTest(_T("1+\n"), ecUNEXPECTED_NEWLINE);
	iNumErr += ThrowTest(_T("a*\n"), ecUNEXPECTED_NEWLINE);
	iNumErr += ThrowTest(_T("va[\n"), ecUNEXPECTED_NEWLINE);
	iNumErr += ThrowTest(_T("(true) ? \n"), ecUNEXPECTED_NEWLINE);
	iNumErr += ThrowTest(_T("(true) ? 10:\n"), ecUNEXPECTED_NEWLINE);

	// Expressions spanning multiple lines
	iNumErr += EqnTest(_T("a=1\n")
		_T("b=2\n")
		_T("c=3\n")
		_T("a+b+c"), 6., true);

	// Ending an expression with a newline
	iNumErr += EqnTest(_T("3\n"), 3., true);
	iNumErr += EqnTest(_T("1+2\n"), 3., true);
	iNumErr += EqnTest(_T("\n1+2\n"), 3., true);
	iNumErr += EqnTest(_T("\n1+2\n\na+b"), 3., true);

	// Testing comments
	/* 20130107 Not yet...
		iNumErr += EqnTest(_T("a=10 % this is a comment\n")
		_T("b=23 % this is another comment\n")
		_T("a+b"), 33, true);
		*/
	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
int ParserTester::TestValReader()
{
	int  iNumErr = 0;
	*m_stream << _T("testing value reader...");

	// Hex value reader
	iNumErr += EqnTest(_T("0x1"), 1., true);
	iNumErr += EqnTest(_T("0x1+0x2"), 3., true);
	iNumErr += EqnTest(_T("0xff"), 255., true);

	// Reading of binary values
	iNumErr += EqnTest(_T("0b1"), 1., true);
	iNumErr += EqnTest(_T("0b01"), 1., true);
	iNumErr += EqnTest(_T("0b11"), 3., true);
	iNumErr += EqnTest(_T("0b011"), 3., true);
	iNumErr += EqnTest(_T("0b11111111"), 255., true);
	iNumErr += EqnTest(_T("b*0b011"), 6.0, true);
	iNumErr += EqnTest(_T("0b1111111111111111111111111111111"), 2147483647., true);
	iNumErr += EqnTest(_T("0b10000000000000000000000000000000"), 2147483648., true);
	iNumErr += EqnTest(_T("0b11111111111111111111111111111111"), 4294967295., true);
	iNumErr += EqnTest(_T("0b11111111111111111111111111111111==0xffffffff"), true, true);
	iNumErr += ThrowTest(_T("0b100000000000000000000000000000000"), ecUNDEFINED);

	// string value reader
	iNumErr += EqnTest(_T("\"hallo\""), _T("hallo"), true);

	// boolean value reader
	iNumErr += EqnTest(_T("true"), true, true);
	iNumErr += EqnTest(_T("false"), false, true);

	// boolean value reader
	iNumErr += EqnTest(_T("true"), true, true);
	iNumErr += EqnTest(_T("false"), false, true);

	// mixed
	iNumErr += EqnTest(_T("0b011+0xef"), 242., true);

	Assessment(iNumErr);
	return iNumErr;
}

//---------------------------------------------------------------------------
void ParserTester::AddTest(testfun_type a_pFun)
{
	m_vTestFun.push_back(a_pFun);
}

//---------------------------------------------------------------------------
int ParserTester::Run()
{
	int iStat = 0;
	try
	{
		for (int i = 0; i < (int)m_vTestFun.size(); ++i)
		{
			m_bMatlabIndex = false;
			iStat += (this->*m_vTestFun[i])();
		}
	}
	catch (ParserError &e)
	{
		*m_stream << e.GetMsg() << endl;
		*m_stream << e.GetToken() << endl;
		Abort();
	}
	catch (std::exception &e)
	{
		*m_stream << e.what() << endl;
		Abort();
	}
	catch (...)
	{
		*m_stream << _T("Internal error");
		Abort();
	}

	if (iStat == 0)
	{
		*m_stream << _T("Test passed (") << ParserTester::c_iCount << _T(" expressions)") << endl;
	}
	else
	{
		*m_stream << _T("Test failed with ") << iStat
			<< _T(" errors (") << ParserTester::c_iCount
			<< _T(" expressions)") << endl;
	}
	ParserTester::c_iCount = 0;

#ifdef MUP_LEAKAGE_REPORT
	// All tokens must have been destroyed by now, verify this
	IToken::LeakageReport();
#endif

	return iStat;
}

//---------------------------------------------------------------------------
int ParserTester::ThrowTest(const string_type &a_sExpr, int a_nErrc, int a_nPos, string_type a_sIdent)
{
	ParserTester::c_iCount++;

	try
	{
		ParserX p;
		if (m_bMatlabIndex)
			p.SetIndexStyle(idxPARENTHESES, 1);

		// Add variables
		Value vVarVal[] = { 1., 2., 3., -2. };
		p.DefineVar(_T("a"), Variable(&vVarVal[0]));
		p.DefineVar(_T("b"), Variable(&vVarVal[1]));
		p.DefineVar(_T("c"), Variable(&vVarVal[2]));
		p.DefineVar(_T("d"), Variable(&vVarVal[3]));

		// Add functions
		p.DefineFun(new FunReturnFalse);

		// array variables
		Value aVal1(3, 0);
		aVal1.At(0) = (float_type)1.0;
		aVal1.At(1) = (float_type)2.0;
		aVal1.At(2) = (float_type)3.0;

		Value aVal2(3, 0);
		aVal2.At(0) = (float_type)4.0;
		aVal2.At(1) = (float_type)3.0;
		aVal2.At(2) = (float_type)2.0;

		Value aVal3(4, 0);
		aVal3.At(0) = (float_type)4.0;
		aVal3.At(1) = (float_type)3.0;
		aVal3.At(2) = (float_type)2.0;
		aVal3.At(3) = (float_type)5.0;

		Value aVal4(4, 0);
		aVal4.At(0) = (float_type)4.0;
		aVal4.At(1) = false;
		aVal4.At(2) = _T("hallo");

		// Matrix variables
		Value m1(3, 3, 0);
		m1.At(0, 0) = 1.;
		m1.At(1, 1) = 1.;
		m1.At(2, 2) = 1.;

		Value m2(3, 3, 0);
		m2.At(0, 0) = 1.;  m2.At(0, 1) = 2.;  m2.At(0, 2) = 3.;
		m2.At(1, 0) = 4.;  m2.At(1, 1) = 5.;  m2.At(1, 2) = 6.;
		m2.At(2, 0) = 7.;  m2.At(2, 1) = 8.;  m2.At(2, 2) = 9.;

		p.DefineVar(_T("m1"), Variable(&m1));
		p.DefineVar(_T("m2"), Variable(&m2));
		p.DefineVar(_T("va"), Variable(&aVal1));
		p.DefineVar(_T("vb"), Variable(&aVal2));
		p.DefineVar(_T("vc"), Variable(&aVal3));
		p.DefineVar(_T("vd"), Variable(&aVal4));

		p.SetExpr(a_sExpr);
		Value fRes = p.Eval();
	}
	catch (ParserError &e)
	{
		// output the formula in case of an failed test
		if (a_nErrc != e.GetCode())
		{
			*m_stream << _T("\n  ")
				<< _T("Expression: \"") << a_sExpr
				<< _T("\"  Code:") << e.GetCode()
				<< _T("  Expected:") << a_nErrc;
		}

		// Check whether the error is reported at the correct expression position
		if (a_nPos != -1 && a_nPos != e.GetPos())
		{
			*m_stream << _T("\n  ")
				<< _T("Invalid error position: \"") << a_sExpr
				<< _T("\"  Pos:") << e.GetPos()
				<< _T("  Expected:") << a_nPos;
		}

		if (a_sIdent.length() && a_sIdent != e.GetContext().Ident)
		{
			*m_stream << _T("\n  ")
				<< _T("Invalid identifier: \"") << a_sExpr
				<< _T("\"  Ident:") << e.GetContext().Ident
				<< _T("  Expected:") << a_sIdent;
		}

		return (a_nErrc == e.GetCode() && (a_nPos == -1 || a_nPos == e.GetPos())) ? 0 : 1;
	}

	*m_stream << _T("\n  ")
		<< _T("Expression failed: \"")
		<< a_sExpr
		<< _T("\"  (no exception raised).");

	return 1;
}

//---------------------------------------------------------------------------
int ParserTester::EqnTest(const string_type &a_str, Value a_val, bool a_fPass, int nExprVar, bool evaluateOnce)
{
	ParserTester::c_iCount++;
	int iRet(1);
	Value fVal[5];

	try
	{
		// p1 is a pointer since I'm going to delete it in order to test if
		// parsers after copy construction still refer to members of the deleted object.
		// !! If this is the case this function will crash !!
		std::unique_ptr<ParserX> p1(new ParserX());
		if (m_bMatlabIndex)
			p1->SetIndexStyle(idxPARENTHESES, 1);

		// Add variables
		Value vVarVal[] = { 1., 2., 3., -2., -1.};

		// m1 is the identity matrix
		Value m1(3, 3, 0);
		m1.At(0, 0) = 1.;
		m1.At(1, 1) = 1.;
		m1.At(2, 2) = 1.;

		// m2 is the identity matrix
		Value m2(3, 3, 0);
		m2.At(0, 0) = 1.;  m2.At(0, 1) = 2.;  m2.At(0, 2) = 3.;
		m2.At(1, 0) = 4.;  m2.At(1, 1) = 5.;  m2.At(1, 2) = 6.;
		m2.At(2, 0) = 7.;  m2.At(2, 1) = 8.;  m2.At(2, 2) = 9.;

		p1->DefineOprt(new DbgSillyAdd);
		p1->DefineFun(new FunTest0);
		p1->DefineFun(new FunReturnFalse);
		p1->DefineFun(new FunTestMultiRet);
		p1->DefineFun(new FunTestFirst);

		p1->DefineVar(_T("a"), Variable(&vVarVal[0]));
		p1->DefineVar(_T("b"), Variable(&vVarVal[1]));
		p1->DefineVar(_T("c"), Variable(&vVarVal[2]));
		p1->DefineVar(_T("d"), Variable(&vVarVal[3]));
		p1->DefineVar(_T("f"), Variable(&vVarVal[4]));
		p1->DefineVar(_T("m1"), Variable(&m1));
		p1->DefineVar(_T("m2"), Variable(&m2));

		// Add constants
		p1->DefineConst(_T("const"), 1.);
		p1->DefineConst(_T("const1"), 2.);
		p1->DefineConst(_T("const2"), 3.);
		p1->DefineConst(_T("organisation"), _T("ACME")); // #115

		// some vector variables
		Value aVal1(3, 0);
		aVal1.At(0) = (float_type)1.0;
		aVal1.At(1) = (float_type)2.0;
		aVal1.At(2) = (float_type)3.0;

		Value aVal2(3, 0);
		aVal2.At(0) = (float_type)4.0;
		aVal2.At(1) = (float_type)3.0;
		aVal2.At(2) = (float_type)2.0;
		p1->DefineVar(_T("va"), Variable(&aVal1));
		p1->DefineVar(_T("vb"), Variable(&aVal2));

		// complex variables
		Value cVal[3];
		cVal[0] = mup::cmplx_type(1, 1);
		cVal[1] = mup::cmplx_type(2, 3);
		cVal[2] = mup::cmplx_type(3, 4);
		p1->DefineVar(_T("ca"), Variable(&cVal[0]));
		p1->DefineVar(_T("cb"), Variable(&cVal[1]));
		p1->DefineVar(_T("cc"), Variable(&cVal[2]));

		p1->SetExpr(a_str);

		fVal[0] = p1->Eval();

		if (evaluateOnce)
		{
			// Equations with assignments will have differen results each time
			fVal[1] = fVal[0];
			fVal[2] = fVal[0];
			fVal[3] = fVal[0];
			fVal[4] = fVal[0];
		}
		else
		{
			// Test copy and assignement operators
			std::vector<ParserX> vParser;
			vParser.push_back(*p1);   // Push p1 into the vector
			ParserX p2 = vParser[0];   // take parser from vector

			// destroy the originals from p2
			vParser.clear();              // delete the vector
			p1.reset(0);                  // delete the original

			fVal[1] = p2.Eval();          // If copy constructions does not work
			// we may see a crash here

			// Test assignement operator
			// additionally  disable Optimizer this time
			ParserX p3;
			p3 = p2;
			fVal[2] = p3.Eval();          // If assignment does not work
			// we may see a crash here

			// Calculating a second time will parse from rpn rather than from
			// string. The result must be the same...
			fVal[3] = p3.Eval();

			// Calculate yet another time. There is the possibility of
			// changing variables as a side effect of expression
			// evaluation. So there are really bugs that could make this fail...
			fVal[4] = p3.Eval();

			// Check i number of used variables is correct
			if (nExprVar != -1)
			{
				std::size_t n2 = p2.GetExprVar().size();
				std::size_t n3 = p3.GetExprVar().size();

				if (n2 + n3 != 2 * n2 || int(n2) != nExprVar)
				{
					*m_stream << _T("  Number of expression variables is incorrect. (expected: ")
						<< nExprVar << _T("; detected: ") << n2 << _T(")");
				}
			}
		}

		// Check the three results
		// 1.) computed results must have identic type
		char_type cType = fVal[0].GetType();
		bool bStat = cType == fVal[1].GetType() &&
			cType == fVal[2].GetType() &&
			cType == fVal[3].GetType() &&
			cType == fVal[4].GetType();
		if (!bStat)
		{
			*m_stream << _T("\n  ") << a_str << _T(" :  inconsistent result type (")
				<< fVal[0].GetType() << _T(", ")
				<< fVal[1].GetType() << _T(", ")
				<< fVal[2].GetType() << _T(", ")
				<< fVal[3].GetType() << _T(", ")
				<< fVal[4].GetType() << _T(")");
			return 1;
		}

		if ((cType == 'c' || a_val.GetType() == 'c') && cType != a_val.GetType())
		{
			*m_stream << _T("\n  ") << a_str << _T(" :  Complex value sliced!");
			return 1;
		}

		// Compare the results
		switch (cType)
		{
		case  'i':
		case  'b':
		case  's': bStat = (a_val == fVal[0] &&
			a_val == fVal[1] &&
			a_val == fVal[2] &&
			a_val == fVal[3] &&
			a_val == fVal[4]);
			break;

			// We need more attention for comaring float values due to floating point
			// inaccuracies.
		case  'f':
		{
			bStat = true;
			int num = sizeof(fVal) / sizeof(Value);
			for (int i = 0; i < num; ++i)
				bStat &= (fabs(a_val.GetFloat() - fVal[i].GetFloat()) <= fabs(fVal[i].GetFloat()*0.0001));
		}
		break;

		case 'c':
		{
			bStat = true;
			int num = sizeof(fVal) / sizeof(Value);
			for (int i = 0; i < num; ++i)
			{
				bStat &= (fabs(a_val.GetFloat() - fVal[i].GetFloat()) <= std::max((float_type)1e-15, fabs(fVal[i].GetFloat() * (float_type)0.0000001)));
				bStat &= (fabs(a_val.GetImag() - fVal[i].GetImag()) <= std::max((float_type)1e-15, fabs(fVal[i].GetImag()  * (float_type)0.0000001)));
			}
		}
		break;

		case 'm':
		{
			bStat = true;
			int num = sizeof(fVal) / sizeof(Value);

			for (int i = 0; i < num; ++i)
			{
				struct CheckArray
				{
					CheckArray()
					{}

					bool Check(IValue &v1, IValue &v2)
					{
						if (v1.GetType() != v2.GetType())
							return false;

						if (v1.GetRows() != v2.GetRows() || v1.GetCols() != v2.GetCols())
							return false;

						if (v1.IsMatrix())
						{
							for (int i = 0; i < v1.GetRows(); ++i)
							{
								for (int j = 0; j < v1.GetCols(); ++j)
								{
									if (!Check(v1.At(i, j), v2.At(i, j)))
										return false;
								}
							}

							return true;
						}
						else if (!v1.IsScalar())
						{
							return v1 == v2;
						}
						else
						{
							return (fabs(v1.GetImag() - v2.GetImag()) <= std::max((float_type)1e-15, fabs(v1.GetImag() * (float_type)0.0000001))) &&
								(fabs(v1.GetFloat() - v2.GetFloat()) <= std::max((float_type)1e-15, fabs(v1.GetFloat() * (float_type)0.0000001)));
						}
					}
				} checker;

				bStat = checker.Check(a_val, fVal[i]);
				if (!bStat)
					break;
			}
		}
		break;

		default:
			throw std::runtime_error("Parser return value has an unexpected typecode.");
		}

		iRet = (bStat == a_fPass) ? 0 : 1;
	}
	catch (ParserError &e)
	{
		*m_stream << _T("\n  ") << a_str << _T(" : ") << e.GetMsg();
		return 1;
	}
	catch (std::exception &e)
	{
		*m_stream << _T("\n  ") << a_str << _T(" : ") << e.what() << _T("\n");
		return 1;
	}
	catch (...)
	{
		*m_stream << _T("\n  \"") << a_str << _T("\" : ") << _T("Unexpected Eception");
		return 1;
	}

	if (iRet)
	{
		*m_stream << _T("\n  ") << a_str << _T(" : ") << _T("(at least one incorrect result ")
			<< fVal[0] << _T(", ")
			<< fVal[1] << _T(", ")
			<< fVal[2] << _T(", ")
			<< fVal[3] << _T(", ")
			<< fVal[4] << _T("; expected=") << a_val << _T(")");
	}

	return iRet;
}

//---------------------------------------------------------------------------
/** \brief Internal error in test class Test is going to be aborted. */
void ParserTester::Abort() const
{
	*m_stream << _T("\nTest failed (internal error in test class)") << endl;
	exit(1);
}

//---------------------------------------------------------------------------
void ParserTester::Assessment(int a_iNumErr) const
{
	if (a_iNumErr == 0)
		*m_stream << _T("passed") << endl;
	else
		*m_stream << _T("\n  failed with ") << a_iNumErr << _T(" errors") << endl;
}
MUP_NAMESPACE_END
