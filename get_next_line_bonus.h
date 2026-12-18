/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line_bonus.h                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: omel-kih <omel-kih@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/12 08:51:23 by omel-kih          #+#    #+#             */
/*   Updated: 2026/11/12 19:56:20 by omel-kih         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef GET_NEXT_LINE_BONUS_H
# define GET_NEXT_LINE_BONUS_H

# include <stdlib.h>
# include <unistd.h>

# ifndef FD_MAX
#  define FD_MAX 1024
# endif

# ifndef BUFFER_SIZE
#  define BUFFER_SIZE 4096
# endif

typedef struct s_data
{
	char	*stash;
	ssize_t	start;
	ssize_t	end;
	ssize_t	capacity;
}			t_data;

char		*get_next_line(int fd);
void		stash_copy(char *dest, char *src, ssize_t read_size);
void		data_move(t_data *data, char *buff, ssize_t read_size);
char		*l_class(int fd, char *buff, t_data *data);
char		*baqi_data(t_data *data);

ssize_t		is_new_line(char *s, ssize_t end);
char		*clean_all(char *buff, t_data *data, char *line);
void		re_stash(t_data *data, char *buff, ssize_t size, ssize_t read_size);
char		*len_create(char *s, t_data *data, size_t len);
void		store_data(t_data *data, char *buff, ssize_t read_size);

#endif
