public class Prog {
    static Object max2(Object a, Object b) {
        return (Integer) a > (Integer) b ? a : b;
    }

    static Object max3(Object a, Object b, Object c) {
        return max2(max2(a, b), c);
    }

    public static void run() {
        System.out.println(max3(1, 2, 3));
        System.out.println(max3(9, -2, 3));
        System.out.println(max3(-5, -5, -9));
        Object m = max3(4, 8, 8);
        System.out.println((Integer) m * (Integer) m);
    }
}
