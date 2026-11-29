class Num {
    value: number;

    constructor(value: number) {
        this.value = value;
    }
}

class Str {
    text: string;

    constructor(text: string) {
        this.text = text;
    }
}

class Add {
    left: any;
    right: any;

    constructor(left: any, right: any) {
        this.left = left;
        this.right = right;
    }
}

class Mul {
    left: any;
    right: any;

    constructor(left: any, right: any) {
        this.left = left;
        this.right = right;
    }
}

class Neg {
    inner: any;

    constructor(inner: any) {
        this.inner = inner;
    }
}

class Ref {
    name: string;

    constructor(name: string) {
        this.name = name;
    }
}

class Let {
    name: string;
    value: any;
    body: any;

    constructor(name: string, value: any, body: any) {
        this.name = name;
        this.value = value;
        this.body = body;
    }
}

class Binding {
    name: string;
    value: any;
    next: any;

    constructor(name: string, value: any, next: any) {
        this.name = name;
        this.value = value;
        this.next = next;
    }
}

function lookup(env: any, name: string): any {
    while (env !== null) {
        if (env.name === name) {
            return env.value;
        }
        env = env.next;
    }
    return 0;
}

function evaluate(e: any, env: any): any {
    if (e instanceof Num) {
        return e.value;
    }
    if (e instanceof Str) {
        return e.text;
    }
    if (e instanceof Add) {
        return evaluate(e.left, env) + evaluate(e.right, env);
    }
    if (e instanceof Mul) {
        return evaluate(e.left, env) * evaluate(e.right, env);
    }
    if (e instanceof Neg) {
        return -evaluate(e.inner, env);
    }
    if (e instanceof Ref) {
        return lookup(env, e.name);
    }
    return evaluate(e.body, new Binding(e.name, evaluate(e.value, env), env));
}

function show(e: any): string {
    if (e instanceof Num) {
        return "" + e.value;
    }
    if (e instanceof Str) {
        return "'" + e.text + "'";
    }
    if (e instanceof Add) {
        return "(" + show(e.left) + " + " + show(e.right) + ")";
    }
    if (e instanceof Mul) {
        return show(e.left) + " * " + show(e.right);
    }
    if (e instanceof Neg) {
        return "-" + show(e.inner);
    }
    if (e instanceof Ref) {
        return e.name;
    }
    return "let " + e.name + " = " + show(e.value) + " in " + show(e.body);
}

function size(e: any): number {
    if (e instanceof Add || e instanceof Mul) {
        return 1 + size(e.left) + size(e.right);
    }
    if (e instanceof Neg) {
        return 1 + size(e.inner);
    }
    if (e instanceof Let) {
        return 1 + size(e.value) + size(e.body);
    }
    return 1;
}

function report(e: any): void {
    console.log(show(e) + " => " + evaluate(e, null) + " [" + size(e) + " nodes]");
}

export function run(): void {
    report(new Let("x", new Num(6), new Add(new Mul(new Ref("x"), new Num(7)), new Neg(new Ref("x")))));
    report(new Add(new Str("n="), new Let("y", new Num(2), new Mul(new Ref("y"), new Ref("y")))));
    report(new Add(new Add(new Num(1), new Num(2)), new Str("!")));
    report(new Let("a", new Str("hi"), new Add(new Ref("a"), new Ref("a"))));
    report(new Let("x", new Num(1), new Let("x", new Add(new Ref("x"), new Num(10)), new Mul(new Ref("x"), new Ref("x")))));
    report(new Add(new Ref("unbound"), new Num(5)));
}
