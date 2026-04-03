# include "../includes/cgi.hpp"

# include <unistd.h>
# include <sys/wait.h>
# include <vector>
# include <cstring>

bool CgiHandler::has_cgi_extension(const std::string &path) const {
    std::string::size_type dot_pos = path.rfind('.');
    if (dot_pos == std::string::npos)
        return false;
    std::string extension = path.substr(dot_pos);
    return extension == ".php" || extension == ".py";
}

bool CgiHandler::is_cgi_request(const std::string &path) const {
    return has_cgi_extension(path);
}

std::map<std::string, std::string> CgiHandler::build_environment(const std::string &script_path,
                                                                  const HttpRequest &request) const {
    std::map<std::string, std::string> env;
    env["GATEWAY_INTERFACE"] = "CGI/1.1";
    env["REQUEST_METHOD"] = request.method;
    env["SCRIPT_FILENAME"] = script_path;
    env["SCRIPT_NAME"] = request.target;
    env["REQUEST_URI"] = request.target;
    env["QUERY_STRING"] = "";
    std::string::size_type query_pos = request.target.find('?');
    if (query_pos != std::string::npos)
        env["QUERY_STRING"] = request.target.substr(query_pos + 1);
    env["SERVER_PROTOCOL"] = request.version;
    env["CONTENT_LENGTH"] = "0";
    std::map<std::string, std::string>::const_iterator it = request.headers.find("Content-Length");
    if (it != request.headers.end())
        env["CONTENT_LENGTH"] = it->second;

    it = request.headers.find("Content-Type");
    if (it != request.headers.end())
        env["CONTENT_TYPE"] = it->second;

    it = request.headers.find("Host");
    if (it != request.headers.end())
        env["HTTP_HOST"] = it->second;

    return env;
}

bool CgiHandler::execute(const std::string &script_path,
                         const HttpRequest &request,
                         std::string &output,
                         int &exit_code) const {
    int out_pipe[2];
    int in_pipe[2];
    if (pipe(out_pipe) == -1 || pipe(in_pipe) == -1)
        return false;

    pid_t pid = fork();
    if (pid < 0)
    {
        close(out_pipe[0]);
        close(out_pipe[1]);
        close(in_pipe[0]);
        close(in_pipe[1]);
        std::cout << "fork failed: " << std::strerror(errno) << std::endl;
        return false;
    }

    if (pid == 0) {
        close(out_pipe[0]);
        close(in_pipe[1]);

        dup2(out_pipe[1], STDOUT_FILENO);
        dup2(in_pipe[0], STDIN_FILENO);
        close(out_pipe[1]);
        close(in_pipe[0]);

        std::map<std::string, std::string> env_map = build_environment(script_path, request);
        std::vector<std::string> env_strings;
        std::vector<char*> envp;

        for (std::map<std::string, std::string>::const_iterator it = env_map.begin(); it != env_map.end(); ++it) {
            env_strings.push_back(it->first + "=" + it->second);
        }
        for (size_t i = 0; i < env_strings.size(); ++i)
            envp.push_back(const_cast<char*>(env_strings[i].c_str()));
        envp.push_back(NULL);

        char *const argv[] = {
            const_cast<char*>(script_path.c_str()),
            NULL
        };

        execve(script_path.c_str(), argv, &envp[0]);
        std::cerr << "execve failed: " << std::strerror(errno) << std::endl;
        exit(1);
    }

    close(out_pipe[1]);
    close(in_pipe[0]);

    if (!request.body.empty())
        write(in_pipe[1], request.body.c_str(), request.body.size());
    close(in_pipe[1]);

    char buffer[1024];
    ssize_t bytes_read = 0;
    output.clear();

    while ((bytes_read = read(out_pipe[0], buffer, sizeof(buffer))) > 0)
        output.append(buffer, bytes_read);

    close(out_pipe[0]);

    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status))
        exit_code = WEXITSTATUS(status);
    else
        exit_code = 1;

    return exit_code == 0;
}
