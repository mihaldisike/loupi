#ifndef HOME_ROY_PUBLIC_DITER_CLASS_SCRIPT_H
#define HOME_ROY_PUBLIC_DITER_CLASS_SCRIPT_H

//Keep in sinc with the table using "Table 2 Enum" sql in the wikiRoy

/*
containers::script
this sql REQUIRES a value for each script, even if it is not used yet
in the future we have to invent something better for enum

SELECT
 SFORMAT("
enum class Script : unsigned int {{
{}}};
", group_concat(s SEPARATOR '')) as f

FROM (
SELECT SFORMAT("\t{} = {},
", script, id) as s
FROM containers

) as in1

*/

enum class Script : unsigned int {
	NA        = 0,
	Wordpress = 1,
	PHP       = 2,
	Git       = 3,
	Roundcube = 4,
};

#endif // HOME_ROY_PUBLIC_DITER_CLASS_SCRIPT_H
