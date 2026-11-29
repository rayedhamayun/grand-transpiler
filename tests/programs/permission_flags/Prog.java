class Perms {
    static int READ = 1;
    static int WRITE = 2;
    static int EXEC = 4;
    static int ADMIN = 8;
    int bits = 0;

    Perms grant(int flag) {
        bits = bits | flag;
        return this;
    }

    Perms revoke(int flag) {
        bits = bits & ~flag;
        return this;
    }

    Perms toggle(int flag) {
        bits ^= flag;
        return this;
    }

    boolean has(int flag) {
        return (bits & flag) == flag;
    }

    String text() {
        return (has(Perms.READ) ? "r" : "-") + (has(Perms.WRITE) ? "w" : "-") + (has(Perms.EXEC) ? "x" : "-") + (has(Perms.ADMIN) ? "A" : "-");
    }

    int count() {
        int n = 0;
        int b = bits;
        while (b != 0) {
            n += b & 1;
            b = b >> 1;
        }
        return n;
    }
}

public class Prog {
    public static void run() {
        Perms p = new Perms().grant(Perms.READ).grant(Perms.WRITE);
        System.out.println(p.text() + " " + p.bits + " " + p.count());
        p.toggle(Perms.EXEC).revoke(Perms.WRITE);
        System.out.println(p.text() + " " + p.bits + " " + p.count());
        p.grant(Perms.READ | Perms.WRITE | Perms.ADMIN).toggle(Perms.READ);
        System.out.println(p.text() + " " + p.bits + " " + p.count() + " " + (p.has(Perms.WRITE | Perms.ADMIN) ? "power" : "limited"));
        System.out.println((p.bits << 2) + " " + (p.bits >> 1) + " " + (~p.bits & 15));
    }
}
