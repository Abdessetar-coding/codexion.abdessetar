/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   args_parse.c                                         :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/*
** atoi() cannot tell "12" from "12abc" or detect a minus sign, so the
** format is validated by hand before any conversion happens.
*/
int	parse_uint(const char *s, long long *out)
{
	long long	val;
	int			i;

	if (!s || s[0] == '\0')
		return (0);
	val = 0;
	i = 0;
	while (s[i])
	{
		if (s[i] < '0' || s[i] > '9')
			return (0);
		val = val * 10 + (s[i] - '0');
		if (val > 2147483647)
			return (0);
		i++;
	}
	*out = val;
	return (1);
}

int	parse_scheduler(const char *s, t_sched *out)
{
	if (strcmp(s, POLICY_FIFO_STR) == 0)
	{
		*out = POLICY_FIFO;
		return (1);
	}
	if (strcmp(s, POLICY_EDF_STR) == 0)
	{
		*out = POLICY_EDF;
		return (1);
	}
	return (0);
}
