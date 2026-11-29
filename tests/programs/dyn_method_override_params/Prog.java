class Scaler {
    int apply(int value) {
        return value * 2;
    }
}

class Tripler extends Scaler {
    @Override
    int apply(int value) {
        return value * 3;
    }
}

public class Prog {
    static int run2(Scaler s, int v) {
        return s.apply(v);
    }

    public static void run() {
        System.out.println(run2(new Scaler(), 5));
        System.out.println(run2(new Tripler(), 5));
    }
}
