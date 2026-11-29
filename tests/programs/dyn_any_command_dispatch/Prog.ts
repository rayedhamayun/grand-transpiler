function exec(cmd: any, arg: any): any {
    if (cmd === "add") {
        return arg + 1;
    }
    if (cmd === "neg") {
        return -arg;
    }
    if (cmd === "say") {
        return "said " + arg;
    }
    return null;
}

function show(r: any): string {
    return r === null ? "unknown" : "" + r;
}

export function run(): void {
    console.log(show(exec("add", 4)));
    console.log(show(exec("neg", 4)));
    console.log(show(exec("say", 4)));
    console.log(show(exec("jump", 4)));
    const r = exec("add", exec("neg", 10));
    console.log(show(r));
}
