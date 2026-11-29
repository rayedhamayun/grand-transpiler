abstract class Handler {
    abstract int handle(int input);

    int twice(int input) {
        return handle(handle(input));
    }
}

class Adder extends Handler {
    @Override
    int handle(int input) {
        return input + 3;
    }
}

public class Prog {
    public static void run() {
        Handler h = new Adder();
        System.out.println(h.handle(1));
        System.out.println(h.twice(10));
    }
}
