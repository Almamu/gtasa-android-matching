#pragma once

// The DWARF names this header for _rwIEEEFloatShapeType; the macros (RenderWare's float acos) aren't in the DWARF

typedef union _rwIEEEFloatShapeType _rwIEEEFloatShapeType;

union _rwIEEEFloatShapeType
{
    float value;
    unsigned int word;
};

// RenderWare's (macros, not in the DWARF)
#define _RW_GET_FLOAT_WORD(i, d) \
    do \
    { \
        _rwIEEEFloatShapeType gf_u; \
        gf_u.value = (d); \
        (i) = gf_u.word; \
    } while (0)

#define _RW_SET_FLOAT_WORD(d, i) \
    do \
    { \
        _rwIEEEFloatShapeType sf_u; \
        sf_u.word = (i); \
        (d) = sf_u.value; \
    } while (0)

#define _RW_one ((float)1.0000000000e+00)
#define _RW_pi ((float)3.1415925026e+00)
#define _RW_pio2_hi ((float)1.5707962513e+00)
#define _RW_pio2_lo ((float)7.5497894159e-08)
#define _RW_pS0 ((float)1.6666667163e-01)
#define _RW_pS1 ((float)-3.2556581497e-01)
#define _RW_pS2 ((float)2.0121252537e-01)
#define _RW_pS3 ((float)-4.0055535734e-02)
#define _RW_pS4 ((float)7.9153501429e-04)
#define _RW_pS5 ((float)3.4793309169e-05)
#define _RW_qS1 ((float)-2.4033949375e+00)
#define _RW_qS2 ((float)2.0209457874e+00)
#define _RW_qS3 ((float)-6.8828397989e-01)
#define _RW_qS4 ((float)7.7038154006e-02)

#define RwIEEEACosfMacro(result, x) \
    { \
        int hx, ix; \
        float z, q, p, df, s, r, c, w; \
\
        _RW_GET_FLOAT_WORD(hx, x); \
        ix = hx & 0x7fffffff; \
        if (ix >= 0x3f800000) \
        { \
            (result) = (hx > 0) ? ((float)0) : rwPI; \
        } \
        else if (ix < 0x3f000000) \
        { \
            if (ix <= 0x23000000) \
            { \
                (result) = _RW_pio2_hi + _RW_pio2_lo; \
            } \
            else \
            { \
                z = (x) * (x); \
                p = z * (_RW_pS0 + z * (_RW_pS1 + z * (_RW_pS2 + z * (_RW_pS3 + z * (_RW_pS4 + z * _RW_pS5))))); \
                q = _RW_one + z * (_RW_qS1 + z * (_RW_qS2 + z * (_RW_qS3 + z * _RW_qS4))); \
                r = p / q; \
                (result) = _RW_pio2_hi - ((x) - (_RW_pio2_lo - (x) * r)); \
            } \
        } \
        else if (hx < 0) \
        { \
            z = (_RW_one + (x)) * ((float)0.5); \
            p = z * (_RW_pS0 + z * (_RW_pS1 + z * (_RW_pS2 + z * (_RW_pS3 + z * (_RW_pS4 + z * _RW_pS5))))); \
            q = _RW_one + z * (_RW_qS1 + z * (_RW_qS2 + z * (_RW_qS3 + z * _RW_qS4))); \
            s = _rwSqrt(z); \
            r = p / q; \
            w = r * s - _RW_pio2_lo; \
            (result) = _RW_pi - ((float)2.0) * (s + w); \
        } \
        else \
        { \
            int idf; \
\
            z = (_RW_one - (x)) * ((float)0.5); \
            s = _rwSqrt(z); \
            df = s; \
            _RW_GET_FLOAT_WORD(idf, df); \
            _RW_SET_FLOAT_WORD(df, idf & 0xfffff000); \
            c = (z - df * df) / (s + df); \
            p = z * (_RW_pS0 + z * (_RW_pS1 + z * (_RW_pS2 + z * (_RW_pS3 + z * (_RW_pS4 + z * _RW_pS5))))); \
            q = _RW_one + z * (_RW_qS1 + z * (_RW_qS2 + z * (_RW_qS3 + z * _RW_qS4))); \
            r = p / q; \
            w = r * s + c; \
            (result) = ((float)2.0) * (df + w); \
        } \
    }
