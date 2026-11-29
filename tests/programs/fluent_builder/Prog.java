class Request {
    String method;
    String path;
    String headers;
    int retries;

    Request(String method, String path, String headers, int retries) {
        this.method = method;
        this.path = path;
        this.headers = headers;
        this.retries = retries;
    }

    String describe() {
        return method + " " + path + " [" + headers + "] x" + retries;
    }
}

class RequestBuilder {
    private String method = "GET";
    private String path = "/";
    private String headers = "";
    private int retries = 0;

    RequestBuilder post() {
        method = "POST";
        return this;
    }

    RequestBuilder to(String path) {
        this.path = path;
        return this;
    }

    RequestBuilder header(String name, String value) {
        headers = headers + (headers.equals("") ? "" : "; ") + name + "=" + value;
        return this;
    }

    RequestBuilder retry(int times) {
        retries += times;
        return this;
    }

    Request build() {
        return new Request(method, path, headers, retries);
    }
}

public class Prog {
    public static void run() {
        System.out.println(new RequestBuilder().build().describe());
        RequestBuilder b = new RequestBuilder().post().to("/upload").header("type", "json");
        System.out.println(b.retry(2).build().describe());
        System.out.println(b.header("auth", "token").retry(1).build().describe());
    }
}
