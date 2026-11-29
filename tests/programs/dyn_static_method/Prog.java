class MathBox {
    static int clamp(int value, int low, int high) {
        if (value < low) {
            return low;
        }
        if (value > high) {
            return high;
        }
        return value;
    }
}

public class Prog {
    public static void run() {
        System.out.println(MathBox.clamp(15, 0, 10));
        System.out.println(MathBox.clamp(-4, 0, 10));
        System.out.println(MathBox.clamp(6, 0, 10));
    }
}
