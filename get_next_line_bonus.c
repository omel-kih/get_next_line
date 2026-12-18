/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_bonus.c                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: omel-kih <omel-kih@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/12 08:50:12 by omel-kih          #+#    #+#             */
/*   Updated: 2026/11/13 16:01:04 by omel-kih         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "get_next_line_bonus.h"

char	*get_next_line(int fd)
{
	static t_data	data[FD_MAX];
	char			*buff;
	char			*line;

	buff = NULL;
	line = NULL;
	if (fd < 0 || fd >= FD_MAX || BUFFER_SIZE <= 0)
		return (NULL);
	if (data[fd].stash)
		line = baqi_data(&data[fd]);
	if (!line)
	{
		buff = malloc(BUFFER_SIZE + 1);
		if (!buff)
			return (clean_all(buff, &data[fd], line));
		line = l_class(fd, buff, &data[fd]);
	}
	if (!line)
		return (clean_all(buff, &data[fd], line));
	free(buff);
	return (line);
}

void	stash_copy(char *dest, char *src, ssize_t read_size)
{
	ssize_t	i;

	i = 0;
	while (i < read_size)
	{
		dest[i] = src[i];
		i++;
	}
	dest[i] = '\0';
}

void	data_move(t_data *data, char *buff, ssize_t read_size)
{
	ssize_t	i;

	i = 0;
	while (i < (data->end - data->start))
	{
		data->stash[i] = data->stash[data->start + i];
		i++;
	}
	data->end = i;
	stash_copy(&data->stash[data->end], buff, read_size);
	data->end += read_size;
	data->start = 0;
}

char	*l_class(int fd, char *buff, t_data *data)
{
	ssize_t	read_size;
	ssize_t	ln;

	while (1)
	{
		read_size = read(fd, buff, BUFFER_SIZE);
		if (read_size == 0)
		{
			if (!data->stash || data->end == data->start)
				return (NULL);
			return (len_create(&data->stash[data->start], data, data->end
					- data->start));
		}
		if (read_size < 0)
			return (NULL);
		store_data(data, buff, read_size);
		if (!data->stash)
			return (NULL);
		ln = is_new_line(&data->stash[data->start], data->end - data->start);
		if (ln >= 0)
			return (len_create(&data->stash[data->start], data, ln + 1));
	}
}

char	*baqi_data(t_data *data)
{
	ssize_t	ln;

	ln = is_new_line(&data->stash[data->start], data->end - data->start);
	if (ln >= 0)
		return (len_create(&data->stash[data->start], data, ln + 1));
	return (NULL);
}
