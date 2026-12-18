/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_utils_bonus.c                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: omel-kih <omel-kih@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/12 08:53:07 by omel-kih          #+#    #+#             */
/*   Updated: 2026/11/12 08:53:19 by omel-kih         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "get_next_line_bonus.h"

ssize_t	is_new_line(char *s, ssize_t end)
{
	ssize_t	i;

	i = 0;
	while (i < end)
	{
		if (s[i] == '\n')
			return (i);
		i++;
	}
	return (-1);
}

char	*clean_all(char *buff, t_data *data, char *line)
{
	data->start = 0;
	data->end = 0;
	data->capacity = 0;
	if (buff)
		free(buff);
	if (data->stash)
	{
		free(data->stash);
		data->stash = NULL;
	}
	if (line)
		free(line);
	return (NULL);
}

void	re_stash(t_data *data, char *buff, ssize_t size, ssize_t read_size)
{
	char	*tmp;
	ssize_t	baqi;

	tmp = data->stash;
	baqi = data->end - data->start;
	data->stash = malloc(sizeof(char) * size + 1);
	if (!data->stash)
	{
		free(tmp);
		return ;
	}
	if (data->capacity > 0)
	{
		stash_copy(data->stash, &tmp[data->start], baqi);
		data->start = 0;
		data->end = baqi;
		free(tmp);
	}
	data->capacity = size;
	stash_copy(&data->stash[data->end], buff, read_size);
	data->end += read_size;
}

char	*len_create(char *s, t_data *data, size_t len)
{
	char	*line;

	if (!s || !len)
		return (NULL);
	line = malloc(sizeof(char) * len + 1);
	if (!line)
		return (NULL);
	stash_copy(line, s, len);
	data->start += len;
	return (line);
}

void	store_data(t_data *data, char *buff, ssize_t read_size)
{
	ssize_t	x;

	x = 32;
	if (read_size <= data->capacity - data->end)
	{
		stash_copy(&data->stash[data->end], buff, read_size);
		data->end += read_size;
	}
	else if (read_size + (data->end - data->start) <= data->capacity)
		data_move(data, buff, read_size);
	else
	{
		while (read_size + (data->end - data->start) > x)
			x *= 2;
		re_stash(data, buff, x, read_size);
	}
}
