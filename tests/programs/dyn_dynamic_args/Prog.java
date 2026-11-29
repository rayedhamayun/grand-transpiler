class Calc {
    int total = 0;

    Calc add(int amount) {
        total = total + amount;
        return this;
    }
}

public class Prog {
    public static void run() {
        Calc calc = new Calc();
        int step = 5;
        int big = step * 10;
        calc.add(step).add(big);
        System.out.println(calc.total);
    }
}
