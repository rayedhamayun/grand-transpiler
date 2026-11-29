class Instr {
    op: string;
    arg: any;
    next: any = null;
    target: any = null;

    constructor(op: string, arg: any) {
        this.op = op;
        this.arg = arg;
    }
}

class Frame {
    value: any;
    below: any;

    constructor(value: any, below: any) {
        this.value = value;
        this.below = below;
    }
}

class Machine {
    stack: any = null;
    output = "";
    steps = 0;

    push(v: any): void {
        this.stack = new Frame(v, this.stack);
    }

    pop(): any {
        const top = this.stack;
        this.stack = top.below;
        return top.value;
    }

    depth(): number {
        let n = 0;
        let f = this.stack;
        while (f !== null) {
            n++;
            f = f.below;
        }
        return n;
    }

    run(start: any): string {
        let pc = start;
        while (pc !== null && this.steps < 200) {
            this.steps++;
            const op = pc.op;
            let next = pc.next;
            if (op === "push") {
                this.push(pc.arg);
            } else if (op === "add") {
                const b = this.pop();
                const a = this.pop();
                this.push(a + b);
            } else if (op === "mul") {
                const b = this.pop();
                const a = this.pop();
                this.push(a * b);
            } else if (op === "dup") {
                const a = this.pop();
                this.push(a);
                this.push(a);
            } else if (op === "swap") {
                const b = this.pop();
                const a = this.pop();
                this.push(b);
                this.push(a);
            } else if (op === "print") {
                this.output = this.output + this.pop() + " ";
            } else if (op === "jz") {
                if (this.pop() === 0) {
                    next = pc.target;
                }
            } else if (op === "jmp") {
                next = pc.target;
            }
            pc = next;
        }
        return this.output;
    }
}

function link(a: any, b: any): any {
    a.next = b;
    return b;
}

function program1(): any {
    const start = new Instr("push", "sum=");
    let at = link(start, new Instr("push", 2));
    at = link(at, new Instr("push", 3));
    at = link(at, new Instr("add", null));
    at = link(at, new Instr("add", null));
    link(at, new Instr("print", null));
    return start;
}

function countdown(from: number): any {
    const start = new Instr("push", from);
    const loop = link(start, new Instr("dup", null));
    let at = link(loop, new Instr("print", null));
    at = link(at, new Instr("push", -1));
    at = link(at, new Instr("add", null));
    at = link(at, new Instr("dup", null));
    const test = link(at, new Instr("jz", null));
    const back = link(test, new Instr("jmp", null));
    const end = link(back, new Instr("push", "done"));
    link(end, new Instr("print", null));
    test.target = end;
    back.target = loop;
    return start;
}

function program3(): any {
    const start = new Instr("push", "ab");
    let at = link(start, new Instr("dup", null));
    at = link(at, new Instr("add", null));
    at = link(at, new Instr("push", 6));
    at = link(at, new Instr("push", 7));
    at = link(at, new Instr("mul", null));
    at = link(at, new Instr("swap", null));
    at = link(at, new Instr("print", null));
    link(at, new Instr("print", null));
    return start;
}

export function run(): void {
    const m = new Machine();
    console.log(m.run(program1()) + "| " + m.steps + " " + m.depth());
    const c = new Machine();
    console.log(c.run(countdown(3)) + "| " + c.steps + " " + c.depth());
    const p = new Machine();
    console.log(p.run(program3()) + "| " + p.steps + " " + p.depth());
}
