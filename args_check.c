/* ************************************************************************** */
/*                                                                            */
/*                                                          :::      :::::::: */
/*   args_check.c                                         :+:      :+:    :+: */
/*                                                        +:+ +:+         +:+ */
/*   By: abdox <abdox@student.42.fr>                       +#+  +:+       +#+ */
/*                                                          +#+#+#+#+#+   +#+ */
/*   Created: 2026/06/20 17:07:00 by abdox                         #+#    #+# */
/*   Updated: 2026/06/20 17:07:00 by abdox                  ###   ########.fr */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	parse_all(char **argv, long long *vals)
{
	int	i;

	i = 0;
	while (i < 7)
	{
		if (!parse_uint(argv[i + 1], &vals[i]))
			return (0);
		i++;
	}
	return (1);
}

static int	validate_ranges(long long *vals)
{
	if (vals[0] < 1)
	{
		print_error("number_of_coders must be at least 1");
		return (0);
	}
	if (vals[5] < 1)
	{
		print_error("number_of_compiles_required must be at least 1");
		return (0);
	}
	return (1);
}

static void	assign_params(t_params *p, long long *vals)
{
	p->n_coders = (int)vals[0];
	p->t_burnout = vals[1];
	p->t_compile = vals[2];
	p->t_debug = vals[3];
	p->t_refactor = vals[4];
	p->n_required = (int)vals[5];
	p->cooldown = vals[6];
}

int	check_args(int argc, char **argv, t_params *p)
{
	long long	vals[7];

	if (argc != 9)
	{
		print_error("wrong number of arguments");
		return (0);
	}
	if (!parse_all(argv, vals))
	{
		print_error("arguments 1-7 must be non-negative integers");
		return (0);
	}
	if (!validate_ranges(vals))
		return (0);
	if (!parse_scheduler(argv[8], &p->scheduler))
	{
		print_error("scheduler must be 'fifo' or 'edf'");
		return (0);
	}
	assign_params(p, vals);
	return (1);
}
