
#ifndef HANDLING_HPP
# define HANDLING_HPP

# include <string>
# include <map>
# include <cstddef>
#include "stringUtils.hpp"

class handling
{
	private:
		std::string method;
		std::string path;
		std::string arg;
		std::string version;
		std::string body;
		std::map<std::string, std::string> header;
		size_t contentLength;
		int hasContentLength;

	public:
		handling();
		int process(const std::string& data, size_t maximumBodySize);
		const std::string& getMethod();
		const std::string& getPath();
		const std::string& getArg();
		const std::string& getVersion();
		const std::string& getBody();
		const std::map<std::string, std::string>& getHeaders();
		std::string getHeader(const std::string& name);
		int mustCloseByHttpRules();
		void init();
		int getRequest(const std::string& line);
		int getHeaderFields(const std::string& headerSection);
		int verifyHeader(size_t maximumBodySize);
		int extractPayload(const std::string& data,size_t pos,size_t maximumBodySize);
};

int scanChunkedTransferCodingValue(const std::string& value);
int scanChunkedHeaderFields(const std::string& headerCollection);
int getChunkLengthLine(const std::string& lengthLine,size_t& chunkLength);
int measureChunkedPayloadExtent(const std::string& s,size_t payloadBeginning,size_t& completePayloadExtent);
int getChunkedPayloadForHttpRequest(const std::string& amount,size_t maximumPayloadLength,std::string& payload,int* oversizedPayload);
int inspectDecimalPayloadLength(const std::string& headerCollection,size_t& declaredPayloadLength,int& payloadLengthPresent,int* malformedPayloadLength);
int extractCompleteHttp(std::string& s,std::string& extractedCollection,int* malformedPayloadLength);

#endif
