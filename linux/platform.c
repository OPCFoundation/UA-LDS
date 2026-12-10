/* ========================================================================
 * Copyright (c) 2005-2026, OPC Federation AISBL, All rights reserved.
 *
 * OPC Foundation MIT License 1.00
 * 
 * Permission is hereby granted, free of charge, to any person
 * obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without
 * restriction, including without limitation the rights to use,
 * copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following
 * conditions:
 * 
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 * OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 * OTHER DEALINGS IN THE SOFTWARE.
 *
 * The complete license agreement can be found here:
 * http://opcfoundation.org/License/MIT/1.00/
 * ======================================================================*/

/* system includes */
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

/* local includes */
#include "../config.h"
#include "platform.h"
#include "log.h"


int ualds_platform_drop_privileges(void)
{
    if (getuid() == 0)
    {
        /* process is running as root, drop privileges */
        if (setgid(getgid()) != 0)
        {
            fprintf(stderr, "setgid: Unable to drop group privileges: %s", strerror(errno));
            return -1;
        }
        if (setuid(getuid()) != 0)
        {
            fprintf(stderr, "setuid: Unable to drop user privileges: %s", strerror(errno));
            return -1;
        }
    }
    return 0;
}

void ualds_platform_getconfigfile_path(char *szFilePath, size_t len)
{
    if(getcwd(szFilePath, len) == 0)
    {
        fprintf(stderr, "getcwd: Unable to get current working directory: %s\n", strerror(errno));
        if (len > 0)
        {
            szFilePath[0] = '\0';
        }
        return;
    }
    strlcat(szFilePath, "/ualds.conf", len);
}

void getDefaultCertificateFolder(char *szFolderPath, size_t len)
{
    strlcpy(szFolderPath, "/opt/opcfoundation/ualds/pki", len);
}

void getDefaultLogFilePath(char *szFilePath, size_t len)
{
    strlcpy(szFilePath, "/var/log/opcualds.log", len);
}

int ualds_platform_getfqhostname(char *szHostname, int len)
{
    int ret = gethostname(szHostname, len);

    if (ret != 0) return ret;

    return ualds_platform_gethostbyname(szHostname, szHostname, len);
}

int ualds_platform_gethostbyname(const char* host, char* szHostname, int len)
{
    struct hostent *pEnt = 0;

    UALDS_UNUSED(host);
    pEnt = gethostbyname(szHostname);
    if (pEnt == 0) return -1;

    strncpy(szHostname, pEnt->h_name, len);
    szHostname[len - 1] = 0;

    return 0;
}

int ualds_platform_is_ip_format(const char* host)
{
	int retCode = 1;

    struct addrinfo* result;
    struct addrinfo hints;
    memset(&hints, 0, sizeof(struct addrinfo));
    hints.ai_family = PF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_NUMERICHOST | AI_NUMERICSERV;

    /* resolve the domain name into a list of addresses */
    int ret_error = getaddrinfo(host, NULL, &hints, &result);
    if (ret_error != 0) {
    	retCode = 1;
    }
    else
    {
        if (result->ai_family == AF_INET || result->ai_family == AF_INET6)
        {
        	retCode = 0;
        }
        else
        {
        	retCode = 1;
        }

        freeaddrinfo(result);
    }

	return retCode;
}

/** Linux specific function for onvert IP to hostname .*/
int ualds_platform_convert_ip_to_hostname(char *host, int len)
{
	struct addrinfo *result;
	struct addrinfo hints;
	memset(&hints, 0, sizeof(struct addrinfo));
	hints.ai_family = PF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_NUMERICHOST | AI_NUMERICSERV;

	/* resolve the domain name into a list of addresses */
	int ret_error = getaddrinfo(host, NULL, &hints, &result);
	if (ret_error == 0) {
		if (result->ai_family == AF_INET) {
			struct sockaddr_in *addrIn4 = (struct sockaddr_in*) result->ai_addr;

			char* hostname = malloc(sizeof(char)*len);
			memset(hostname, 0, sizeof(char)*len);
			ret_error = getnameinfo((struct sockaddr*) addrIn4,
					sizeof(*addrIn4), hostname, sizeof(char)*len, NULL, 0, NI_NAMEREQD);
			if (ret_error == 0) {
				strncpy(host, hostname, sizeof(char)*len);
				host[len - 1] = 0;
			}
			free (hostname);
		} else if (result->ai_family == AF_INET6) {
			struct sockaddr_in6 *addrIn6 =
					(struct sockaddr_in6*) result->ai_addr;

			char* hostname = malloc(sizeof(char)*len);
			memset(hostname, 0, sizeof(char)*len);
			ret_error = getnameinfo((struct sockaddr*) addrIn6,
					sizeof(*addrIn6), hostname, sizeof(char)*len, NULL, 0, NI_NAMEREQD);
			if (ret_error == 0) {
				strncpy(host, hostname, sizeof(char)*len);
				host[len - 1] = 0;
			}
			free (hostname);
		}
		freeaddrinfo(result);
	}

	return ret_error;
}

int ualds_platform_convert_hostname_to_ipv4(const char* host, char* ip)
{
    struct addrinfo* result;
    struct addrinfo* res;
    int ret_error;

    /* resolve the domain name into a list of addresses */
    ret_error = getaddrinfo(host, NULL, NULL, &result);
    if (ret_error != 0) {
        return ret_error;
    }

    /* loop over all returned results and do inverse lookup */
    for (res = result; res != NULL; res = res->ai_next) {
        char hostname[1024];
        int error = getnameinfo(res->ai_addr, res->ai_addrlen, hostname, 1024, NULL, 0, 0);
        if (error != 0) {
            //fprintf(stderr, "error in getnameinfo: %s\n", gai_strerror(error));
            ret_error = error;
            continue;
        }

        if (res->ai_family == AF_INET)
        {
            struct sockaddr_in* sockaddr_ipv4 = (struct sockaddr_in *) res->ai_addr;
            char* IP4 = inet_ntoa(sockaddr_ipv4->sin_addr);
            if (IP4)
            {
                strncpy(ip, IP4, strlen(IP4));
                ret_error = 0;
            }
            else
            {
                ret_error = -1;
            }
            break;
        }
    }

    freeaddrinfo(result);

    return ret_error;
}

int ualds_platform_fileexists(const char *szFile)
{
    return 0 == access(szFile, 0);
}

int ualds_platform_mkpath(char *szFilePath)
{
    if (szFilePath == NULL)
    {
        return -1;
    }

    char *path = strdup(szFilePath);
    int ret = 0;
    char *szFind = path;
    char *szFindNext = szFind;
    int mode = UALDS_S_IRWXU | UALDS_S_IRWXG | UALDS_S_IRWXO;

    /* create parent directories */
    if (szFind == NULL)
    {
        return -1;
    }
    while ((ret == 0 || errno == EEXIST) && (szFindNext = strchr(szFind, '/')) != 0)
    {
        if (szFindNext != szFind)
        {
            *szFindNext = 0;   /* replace '/' with \0 */
            ret = mkdir(path, mode);
            if (ret < 0 && errno != EEXIST)
            {
                ualds_log(UALDS_LOG_WARNING, "Failed making %s error %s\n", path, strerror(errno));
            }
            *szFindNext = '/'; /* restore '/' */
        }
        szFind = szFindNext + 1;
    }

    /* create last dir */
    if (ret == 0 || errno == EEXIST)
    {
        ret = mkdir(path, mode);
        if (ret < 0 && errno != EEXIST)
        {
            ualds_log(UALDS_LOG_WARNING, "Failed making %s error %s\n", path, strerror(errno));
        }
    }

    if (ret < 0 && errno == EEXIST)
    {
        ret = 0;
    }

    free(path);
    return ret;
}

void ualds_getOldLogFilename(const char *szLogFileName, char *szOldFileName, size_t bufSize, int maxRotateCount)
{
    time_t rawtime;
    struct tm * timeinfo;
    char time_str[80];

    UALDS_UNUSED(bufSize);
    UALDS_UNUSED(maxRotateCount);
    // TODO: 'maxRotateCount' is currently not supported; so always use the date/time filename
    // get current time in string format
    time(&rawtime);
    timeinfo = localtime(&rawtime);
    strftime(time_str, 80, "%Y-%m-%d_%H-%M-%S", timeinfo);

    strlcpy(szOldFileName, szLogFileName, PATH_MAX);
    strlcat(szOldFileName, "_", PATH_MAX);
    strlcat(szOldFileName, time_str, PATH_MAX);
    strlcat(szOldFileName, ".log", PATH_MAX);
}


int ualds_platform_strcpy_insensitive(const char *s1, const char *s2)
{
    return strcasecmp(s1, s2);
}
