/* RECON: partial 33:2830 */ #line 1 "External/TinyXML/tinystr.cpp"
 























#include "tinyxml.h"

#ifndef TIXML_USE_STL


#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "tinystr.h"

 
TiXmlString::TiXmlString (const char* instring)
{
    size_t newlen;
    char * newstring;

    if (!instring)
    {
        allocated = 0;
        cstring = NULL;
        current_length = 0;
        return;
    }
    newlen = strlen (instring) + 1;
    newstring = new char [newlen];
    memcpy (newstring, instring, newlen);
     
    allocated = newlen;
    cstring = newstring;
    current_length = newlen - 1;
}

 
TiXmlString::TiXmlString (const TiXmlString& copy)
{
    size_t newlen;
    char * newstring;

	 
	if ( &copy == this )
		return;

    if (! copy . allocated)
    {
        allocated = 0;
        cstring = NULL;
        current_length = 0;
        return;
    }
    newlen = copy . length () + 1;
    newstring = new char [newlen];
     
    memcpy (newstring, copy . cstring, newlen);
    allocated = newlen;
    cstring = newstring;
    current_length = newlen - 1;
}

 
void TiXmlString ::operator = (const char * content)
/* RECON: unverified */ {
    size_t newlen;
    char * newstring;

    if (! content)
    {
        empty_it ();
        return;
    }
    newlen = strlen (content) + 1;
    newstring = new char [newlen];
     
    memcpy (newstring, content, newlen);
    empty_it ();
    allocated = newlen;
    cstring = newstring;
    current_length = newlen - 1;
}

 
void TiXmlString ::operator = (const TiXmlString & copy)
{
    size_t newlen;
    char * newstring;

    if (! copy . length ())
    {
        empty_it ();
        return;
    }
    newlen = copy . length () + 1;
    newstring = new char [newlen];
     
    memcpy (newstring, copy . c_str (), newlen);
    empty_it ();
    allocated = newlen;
    cstring = newstring;
    current_length = newlen - 1;
}


 
void TiXmlString::append( const char* str, size_t len )
/* RECON: unverified */ {
    char * new_string;
    size_t new_alloc, new_size, size_suffix;
	
	 
	const char* p = str;
	size_suffix = 0;

	while ( *p && size_suffix < (unsigned)len )
	{
		++p;
		++size_suffix;
	}
    if ( !size_suffix)
        return;

    new_size = length () + size_suffix + 1;
     
    if (new_size > allocated)
    {
         
        new_alloc = assign_new_size (new_size);

         
        new_string = new char [new_alloc];        
        new_string [0] = 0;

         
        if (allocated && cstring)
             
            memcpy (new_string, cstring, length ());

         
         
        memcpy (new_string + length (), 
                str,
                size_suffix);

         
        if (allocated && cstring)
            delete [] cstring;

         
        cstring = new_string;
        allocated = new_alloc;
    }
    else
    {
         
         
        memcpy (cstring + length (), 
                str,
                size_suffix);
    }
    current_length = new_size - 1;
    cstring [current_length] = 0;
}


 
void TiXmlString::append( const char * suffix )
{
    char * new_string;
    size_t new_alloc, new_size;

    new_size = length () + strlen (suffix) + 1;
     
    if (new_size > allocated)
    {
         
        new_alloc = assign_new_size (new_size);

         
        new_string = new char [new_alloc];        
        new_string [0] = 0;

         
        if (allocated && cstring)
            memcpy (new_string, cstring, 1 + length ());
             

         
         
        memcpy (new_string + length (), 
                suffix,
                strlen (suffix) + 1);

         
        if (allocated && cstring)
            delete [] cstring;

         
        cstring = new_string;
        allocated = new_alloc;
    }
    else
    {
         
         
        memcpy (cstring + length (), 
                suffix, 
                strlen (suffix) + 1);
    }
    current_length = new_size - 1;
}

 
 
 
 
 

 
 
 
 
 
 
 


unsigned TiXmlString::find (char tofind, unsigned offset) const
{
    char * lookup;

    if (offset >= length ())
        return (unsigned) notfound;
    for (lookup = cstring + offset; * lookup; lookup++)
        if (* lookup == tofind)
            return (unsigned)(lookup - cstring);
    return (unsigned) notfound;
}


bool TiXmlString::operator == (const TiXmlString & compare) const
/* RECON: different 33:58177 */ {
	if ( allocated && compare.allocated )
	{
		assert( cstring );
		assert( compare.cstring );
		return ( strcmp( cstring, compare.cstring ) == 0 );
 	}
	else if ( length() == 0 && compare.length() == 0 )
	{
		return true;
	}
	return false;
}


bool TiXmlString::operator == (const char* compare) const
/* RECON: unverified */ {
	if ( allocated && compare && *compare )
	{
		assert( cstring );
		return ( strcmp( cstring, compare ) == 0 );
 	}
	else if ( length() == 0 && (!compare || !*compare ) )	 
	{
		return true;
	}
	return false;	
}


bool TiXmlString::operator < (const TiXmlString & compare) const
/* RECON: different 33:16620 */ {
	if ( allocated && compare.allocated )
	{
		assert( cstring );
		assert( compare.cstring );
		return ( strcmp( cstring, compare.cstring ) > 0 );
 	}
	return false;
}


bool TiXmlString::operator > (const TiXmlString & compare) const
/* RECON: different 33:39889 */ {
	if ( allocated && compare.allocated )
	{
		assert( cstring );
		assert( compare.cstring );
		return ( strcmp( cstring, compare.cstring ) < 0 );
 	}
	return false;
}


#endif	 
