class Request {
    method: string;
    path: string;
    headers: string;
    retries: number;

    constructor(method: string, path: string, headers: string, retries: number) {
        this.method = method;
        this.path = path;
        this.headers = headers;
        this.retries = retries;
    }

    describe(): string {
        return this.method + " " + this.path + " [" + this.headers + "] x" + this.retries;
    }
}

class RequestBuilder {
    private method = "GET";
    private path = "/";
    private headers = "";
    private retries = 0;

    post(): RequestBuilder {
        this.method = "POST";
        return this;
    }

    to(path: string): RequestBuilder {
        this.path = path;
        return this;
    }

    header(name: string, value: string): RequestBuilder {
        this.headers = this.headers + (this.headers === "" ? "" : "; ") + name + "=" + value;
        return this;
    }

    retry(times: number): RequestBuilder {
        this.retries += times;
        return this;
    }

    build(): Request {
        return new Request(this.method, this.path, this.headers, this.retries);
    }
}

export function run(): void {
    console.log(new RequestBuilder().build().describe());
    const b = new RequestBuilder().post().to("/upload").header("type", "json");
    console.log(b.retry(2).build().describe());
    console.log(b.header("auth", "token").retry(1).build().describe());
}
