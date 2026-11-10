#include "../headers/main.hpp"

int main(int argc, char** argv)
{
    using namespace std;

    string executable_name = filesystem::path(argv[0]).filename();

    try
    {
        if (executable_name == "proc")
        {
            if (argc != 2)
                throw runtime_error("Wrong number of inputs. Example use ./proc \"number\"\n");

            Process(stoi(argv[1]), "/os_project");
        }
        else if (executable_name == "start")
        {
            float p, n;
            if (argc != 5)
                throw runtime_error("Wrong number of inputs. Example use ./start -p \"propability\" -n \"tries\"\n");
            
            if (string_view(argv[1]) == "-p" && string_view(argv[3]) == "-n")
                {p = stof(argv[2]); n = stoi(argv[4]);}
            else if (string_view(argv[1]) == "-n" && string_view(argv[3]) == "-p")
                {p = stof(argv[4]); n = stoi(argv[2]);}
            else 
                throw runtime_error("Wrong flags or sequence. Example use ./start -p \"propability\" -n \"tries\"\n");

            if (p > 1 || p < 0)
                throw runtime_error("Propability has to be in range [0,1]\n");
            if (n < 0)
                throw runtime_error("Number of tries has to be atleast 0\n");
            Start(p, n, "/os_project");
        }
        else
            throw runtime_error("Wrong executable name. try compiling as ./start or ./proc\n");
    }
    catch (const exception& e)
    {
        cerr << e.what();
        return 1;
    }

    return 0;
}