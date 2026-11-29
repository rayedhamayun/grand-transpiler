using System;

class Request
{
    public string method;
    public string path;
    public string headers;
    public int retries;

    public Request(string method, string path, string headers, int retries)
    {
        this.method = method;
        this.path = path;
        this.headers = headers;
        this.retries = retries;
    }

    public string describe()
    {
        return method + " " + path + " [" + headers + "] x" + retries;
    }
}

class RequestBuilder
{
    private string method = "GET";
    private string path = "/";
    private string headers = "";
    private int retries = 0;

    public RequestBuilder post()
    {
        method = "POST";
        return this;
    }

    public RequestBuilder to(string path)
    {
        this.path = path;
        return this;
    }

    public RequestBuilder header(string name, string value)
    {
        headers = headers + (headers == "" ? "" : "; ") + name + "=" + value;
        return this;
    }

    public RequestBuilder retry(int times)
    {
        retries += times;
        return this;
    }

    public Request build()
    {
        return new Request(method, path, headers, retries);
    }
}

public class Prog
{
    public static void run()
    {
        Console.WriteLine(new RequestBuilder().build().describe());
        RequestBuilder b = new RequestBuilder().post().to("/upload").header("type", "json");
        Console.WriteLine(b.retry(2).build().describe());
        Console.WriteLine(b.header("auth", "token").retry(1).build().describe());
    }
}
