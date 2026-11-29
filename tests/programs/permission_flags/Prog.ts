class Perms {
    static READ = 1;
    static WRITE = 2;
    static EXEC = 4;
    static ADMIN = 8;
    bits = 0;

    grant(flag: number): Perms {
        this.bits = this.bits | flag;
        return this;
    }

    revoke(flag: number): Perms {
        this.bits = this.bits & ~flag;
        return this;
    }

    toggle(flag: number): Perms {
        this.bits ^= flag;
        return this;
    }

    has(flag: number): boolean {
        return (this.bits & flag) === flag;
    }

    text(): string {
        return (this.has(Perms.READ) ? "r" : "-") + (this.has(Perms.WRITE) ? "w" : "-") + (this.has(Perms.EXEC) ? "x" : "-") + (this.has(Perms.ADMIN) ? "A" : "-");
    }

    count(): number {
        let n = 0;
        let b = this.bits;
        while (b !== 0) {
            n += b & 1;
            b = b >> 1;
        }
        return n;
    }
}

export function run(): void {
    const p = new Perms().grant(Perms.READ).grant(Perms.WRITE);
    console.log(p.text() + " " + p.bits + " " + p.count());
    p.toggle(Perms.EXEC).revoke(Perms.WRITE);
    console.log(p.text() + " " + p.bits + " " + p.count());
    p.grant(Perms.READ | Perms.WRITE | Perms.ADMIN).toggle(Perms.READ);
    console.log(p.text() + " " + p.bits + " " + p.count() + " " + (p.has(Perms.WRITE | Perms.ADMIN) ? "power" : "limited"));
    console.log((p.bits << 2) + " " + (p.bits >> 1) + " " + (~p.bits & 15));
}
