#include "engine.hpp"
#include "util.hpp"

std::string Engine::processGet(handling& input, int c, const RequestConfig& config)
{
    if (checkPath(input.getPath()))
	{
        return buildErrorResponse(403, c, config);
	}

	std::string file;

	if (!config.getIndex().empty())
		file = config.getIndex()[0];
		
    util handler;

    std::string path = handler.resolvePath(input.getPath(), config.getRoot());

    struct stat st;

    if (stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
    {
        if (!file.empty())
        {
            std::string indexPath = path + "/" + file;

            if (handler.fileExists(indexPath))
                path = indexPath;
            else if (config.getAutoindex())
            {
                std::string content = handler.generateDirectoryListing(input.getPath(),path);

                if (content.empty())
                    return buildErrorResponse(500, c, config);

                return buildStandardResponse(200,content, c);
            }
            else
                return buildErrorResponse(403, c, config);
        }
        else if (config.getAutoindex())
        {
            std::string content = handler.generateDirectoryListing(input.getPath(),path);

            if (content.empty())
                return buildErrorResponse(500, c, config);

            return buildStandardResponse(200,content,c);
        }
        else
            return buildErrorResponse(403, c, config);
    }

    if (!handler.fileExists(path))
	{
        return buildErrorResponse(404, c, config);
	}

	std::string content = handler.readFile(path);

	return buildStandardResponse(200,content,c);
}

std::string Engine::processPost(handling& input,int c,const RequestConfig& config)
{
	if (checkPath(input.getPath()))
	{
		return buildErrorResponse(403, c, config);
	}

    const std::string& path = input.getPath();

    util handler;

    std::string p = handler.resolvePath(path, config.getRoot());

    int fd = open(p.c_str(),O_CREAT | O_WRONLY | O_TRUNC,0644);

    if (fd < 0)
        return buildErrorResponse(500, c, config);

    const std::string& body = input.getBody();
    size_t n = 0;

    while (n < body.size())
    {
        ssize_t result = write(fd,body.data() + n,body.size() - n);

        if (result <= 0)
        {
            close(fd);
            return buildErrorResponse(500, c, config);
        }

        n += static_cast<size_t>(result);
    }

    close(fd);

    return buildStandardResponse(201, "Created", c);
}

std::string Engine::processDelete(handling& input,int c,const RequestConfig& config)
{
    if (checkPath(input.getPath()))
	{
        return buildErrorResponse(403, c, config);
	}

	util handler;

    std::string path = handler.resolvePath(input.getPath(), config.getRoot());

    if (!handler.fileExists(path))
        return buildErrorResponse(404, c, config);

    if (std::remove(path.c_str()) != 0)
        return buildErrorResponse(500, c, config);

    return buildStandardResponse(204, "", c);
}
