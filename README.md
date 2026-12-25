# :globe_with_meridians: Webserv

*This project has been created as part of the 42 curriculum by jhor, yiwei, wshee.*

## :dart: Description
This is a project to build a robust HTTP server capable of parsing NGINX-style configuration files, handling non-blocking standard I/O for multiple client connections, serving static content, supporting file uploads, handling error codes properly, and executing CGI scripts (e.g., Python or PHP) via sub-processes.

## :memo: Instructions
1. Git clone this project 
```
git clone git@github.com:wyshee14/webserv.git
```
2. Go to the directory
```
cd webserv
```
3. Compile this project
```
make
```
4. Execute the program
```
.webserv <configuration_file>
```
(Note: All configuration files are stored in folder config/) \
5. Open your browser based on the port in configuration file
```
eg: http://localhost:8000
``` 
(Note: this web server can only be run on localhost) \
6. Feel free to play around on the website!

## Resources
1. [NGINX Documentation](https://nginx.org/en/docs/beginners_guide.html)
2. [Practical Nginx: A Beginner’s Step-by-Step Project Guide](https://mohammadtaheri.medium.com/practical-nginx-a-beginners-step-by-step-project-guide-6f4c7540c06f)
3. [CGI Environment Variables](https://www.cgi101.com/book/ch3/text.html)
4. [Non-blocking I/O](https://www.geeksforgeeks.org/c/non-blocking-io-with-pipes-in-c/)
5. [RFC 3875: The Common Gateway Interface (CGI) Version 1.1](https://www.rfc-editor.org/info/rfc3875/)
